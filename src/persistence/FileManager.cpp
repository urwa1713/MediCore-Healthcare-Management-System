#include "persistence/FileManager.hpp"

#include <filesystem>
#include <fstream>
#include <limits>
#include <memory>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cwctype>
#include <functional>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif

namespace medicore
{

namespace
{

void recordDiagnostic(PersistenceReport& report,
                      const std::string& filename,
                      int rowNumber,
                      const std::string& reason)
{
    if (report.diagnosticCount < PersistenceReport::MAX_DIAGNOSTICS)
    {
        report.diagnostics[report.diagnosticCount++] = PersistenceDiagnostic{filename, rowNumber, reason};
    }
    else
    {
        ++report.suppressedDiagnosticCount;
    }
}

bool parseStrictInt(const std::string& raw, int& outValue)
{
    if (raw.empty())
    {
        return false;
    }

    std::size_t idx = 0;
    bool negative = false;
    if (raw[idx] == '-')
    {
        negative = true;
        ++idx;
        if (idx >= raw.size())
        {
            return false;
        }
    }

    long long acc = 0;
    for (; idx < raw.size(); ++idx)
    {
        const char ch = raw[idx];
        if (ch < '0' || ch > '9')
        {
            return false;
        }
        acc = acc * 10 + (ch - '0');
        if (!negative && acc > std::numeric_limits<int>::max())
        {
            return false;
        }
        if (negative && -acc < std::numeric_limits<int>::min())
        {
            return false;
        }
    }

    outValue = static_cast<int>(negative ? -acc : acc);
    return true;
}

bool readLogicalCsvRow(std::istream& in, std::string& outRow)
{
    outRow.clear();
    if (!in.good())
    {
        return false;
    }

    bool inQuotes = false;
    bool gotAny = false;
    char ch = '\0';

    while (in.get(ch))
    {
        gotAny = true;
        if (ch == '"')
        {
            inQuotes = !inQuotes;
            outRow.push_back(ch);
        }
        else if (ch == '\r')
        {
            if (in.peek() == '\n')
            {
                if (inQuotes)
                {
                    outRow.push_back('\n');
                    in.get();
                }
                else
                {
                    in.get();
                    break;
                }
            }
            else if (!inQuotes)
            {
                break;
            }
            else
            {
                outRow.push_back(ch);
            }
        }
        else if (ch == '\n' && !inQuotes)
        {
            break;
        }
        else
        {
            outRow.push_back(ch);
        }
    }

    return gotAny;
}

std::filesystem::path joinPath(const std::string& dir, const std::string& file)
{
    return std::filesystem::u8path(dir) / file;
}

constexpr char doctorsHeader[] = "doctorID,name,specialty,departmentID";
constexpr char departmentsHeader[] = "departmentID,name";
constexpr char edgesHeader[] = "fromDeptID,toDeptID,bidirectional";
constexpr char patientsHeader[] = "patientID,name,age,contact,notes";
constexpr char appointmentsHeader[] = "appointmentID,patientID,arrivalSequence,status";
constexpr char emergenciesHeader[] = "caseID,patientID,demoCategory,priorityScore,intakeSequence,status,destinationDeptID";

namespace fs = std::filesystem;
constexpr const char* stateFiles[] = {"departments.csv", "department_edges.csv", "patients.csv",
                                    "doctors.csv", "appointments.csv", "emergencies.csv"};
constexpr int stateFileCount = sizeof(stateFiles) / sizeof(stateFiles[0]);

// A second app instance must not recover a journal while the writer is still active.
class DataLock
{
public:
    explicit DataLock(const fs::path& directory)
    {
#ifdef _WIN32
        std::error_code error;
        auto path = fs::weakly_canonical(directory, error).wstring();
        if (error) return;
        for (auto& ch : path) ch = static_cast<wchar_t>(std::towlower(ch));
        const auto name = L"Local\\MediCore.CSV." + std::to_wstring(std::hash<std::wstring>{}(path));
        handle_ = ::CreateMutexW(nullptr, FALSE, name.c_str());
        if (!handle_) return;
        const auto result = ::WaitForSingleObject(handle_, 0);
        locked_ = result == WAIT_OBJECT_0 || result == WAIT_ABANDONED;
#else
        descriptor_ = ::open(directory.c_str(), O_RDONLY | O_DIRECTORY);
        locked_ = descriptor_ >= 0 && ::flock(descriptor_, LOCK_EX | LOCK_NB) == 0;
#endif
    }
    ~DataLock()
    {
#ifdef _WIN32
        if (locked_) ::ReleaseMutex(handle_);
        if (handle_) ::CloseHandle(handle_);
#else
        if (descriptor_ >= 0) ::close(descriptor_);
#endif
    }
    DataLock(const DataLock&) = delete;
    DataLock& operator=(const DataLock&) = delete;
    bool acquired() const { return locked_; }

private:
    bool locked_ = false;
#ifdef _WIN32
    HANDLE handle_ = nullptr;
#else
    int descriptor_ = -1;
#endif
};

bool publishJournal(const fs::path& staging, const char* name, const std::string& contents,
                    std::error_code& error)
{
    const auto temporary = staging / "journal.tmp";
    std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
    output << contents;
    output.close();
    if (!output)
    {
        error = std::make_error_code(std::errc::io_error);
        return false;
    }
    fs::rename(temporary, staging / name, error);
    return !error;
}

// A staged CSV disappears only when its replacement reaches the data folder.
// Keep the original backups intact so an interrupted recovery can be retried.
bool recoverSave(const fs::path& target, std::string& message)
{
    const auto staging = target / ".medicore-save";
    std::error_code error;
    if (!fs::exists(staging, error) && !error) return true;

    const auto owner = staging / "managed-v1";
    const auto prepared = staging / "prepared";
    const auto committed = staging / "committed";
    const auto restoreFile = staging / "restore.tmp";
    const auto fail = [&]()
    {
        message = "Could not recover Save All. Check .medicore-save before retrying.";
        if (error) message += " " + error.message();
        return false;
    };
    if (error || !fs::is_directory(staging, error)) return fail();
    if (!fs::exists(owner, error))
    {
        // An empty directory can be left before the ownership marker is written.
        if (!error && fs::is_empty(staging, error) && fs::remove(staging, error)) return true;
        return fail();
    }

    const bool hasPlan = fs::exists(prepared, error);
    if (error) return fail();
    const bool wasCommitted = fs::exists(committed, error);
    if (error) return fail();
    if (hasPlan && !wasCommitted)
    {
        std::ifstream plan(prepared);
        std::string originallyPresent;
        if (!(plan >> originallyPresent) || originallyPresent.size() != stateFileCount ||
            originallyPresent.find_first_not_of("01") != std::string::npos)
            return fail();

        for (int i = 0; i < stateFileCount; ++i)
        {
            const auto filename = stateFiles[i];
            const bool stillStaged = fs::exists(staging / filename, error);
            if (error) return fail();
            if (stillStaged) continue;
            if (originallyPresent[i] == '1')
            {
                const auto backup = staging / (std::string(filename) + ".bak");
                fs::copy_file(backup, restoreFile, fs::copy_options::overwrite_existing, error);
                if (!error) fs::rename(restoreFile, target / filename, error);
            }
            else
            {
                fs::remove(target / filename, error);
            }
            if (error) return fail();
        }
        message = "Recovered previous CSV files after an interrupted Save All.";
    }

    // Resolve the journal before removing its backups. Cleanup can safely resume later.
    fs::remove(prepared, error);
    if (error) return fail();
    for (const auto* filename : stateFiles)
        for (const auto* suffix : {"", ".bak", ".tmp"})
        {
            fs::remove(staging / (std::string(filename) + suffix), error);
            if (error) return fail();
        }
    for (const auto& file : {restoreFile, staging / "journal.tmp", committed, owner})
    {
        fs::remove(file, error);
        if (error) return fail();
    }
    fs::remove(staging, error);
    return error ? fail() : true;
}

void appendReport(PersistenceReport& total, const PersistenceReport& report)
{
    total.recordsLoaded += report.recordsLoaded;
    total.recordsSaved += report.recordsSaved;
    total.skippedInvalidRows += report.skippedInvalidRows;
    total.skippedDuplicateIDs += report.skippedDuplicateIDs;
    total.skippedInvalidReferences += report.skippedInvalidReferences;
    total.missingFilesCreatedOrDefaulted |= report.missingFilesCreatedOrDefaulted;
    for (int i = 0; i < report.diagnosticCount; ++i)
    {
        const auto& diagnostic = report.diagnostics[i];
        recordDiagnostic(total, diagnostic.filename, diagnostic.rowNumber, diagnostic.reason);
    }
    total.suppressedDiagnosticCount += report.suppressedDiagnosticCount;
    if (!total.summaryMessage.empty()) total.summaryMessage += '\n';
    total.summaryMessage += report.summaryMessage;
}

enum class CsvRowResult { Loaded, Metadata, Invalid, Duplicate, InvalidReference };

template <int Columns, typename LoadRow>
bool readCsvRows(std::istream& in, const char* filename, const char* header,
                 PersistenceReport& report, LoadRow loadRow)
{
    std::string row;
    int lineNumber = 1;
    bool firstNonEmpty = true;
    while (readLogicalCsvRow(in, row))
    {
        const int rowNumber = lineNumber++;
        for (char character : row)
            if (character == '\n') ++lineNumber;
        if (row.empty()) continue;
        const bool isHeader = firstNonEmpty && (row == header || row == std::string("\xEF\xBB\xBF") + header);
        firstNonEmpty = false;
        if (isHeader) continue;

        std::string fields[Columns];
        std::string error = "Expected " + std::to_string(Columns) + " CSV columns.";
        const CsvRowResult result = FileManager::parseCsvLine(row, fields, Columns) == Columns
            ? loadRow(fields, error) : CsvRowResult::Invalid;
        switch (result)
        {
        case CsvRowResult::Loaded: ++report.recordsLoaded; continue;
        case CsvRowResult::Metadata: continue;
        case CsvRowResult::Invalid: ++report.skippedInvalidRows; break;
        case CsvRowResult::Duplicate: ++report.skippedDuplicateIDs; break;
        case CsvRowResult::InvalidReference: ++report.skippedInvalidReferences; break;
        }
        recordDiagnostic(report, filename, rowNumber, error);
    }
    if (in.bad())
    {
        report.summaryMessage = std::string("I/O error reading ") + filename + ".";
        return false;
    }
    report.summaryMessage = "Loaded " + std::to_string(report.recordsLoaded) + " record(s) from " + filename + ".";
    return true;
}

template <typename WriteRows>
bool writeCsv(const std::string& directory, const char* filename, const char* header,
              PersistenceReport& report, WriteRows writeRows)
{
    report = PersistenceReport{};
    std::error_code error;
    const auto target = fs::u8path(directory);
    fs::create_directories(target, error);
    if (error)
    {
        report.summaryMessage = "Could not open the CSV data directory: " + error.message();
        return false;
    }
    const DataLock lock(target);
    if (!lock.acquired())
    {
        report.summaryMessage = "Another MediCore operation is using the data directory. Try again.";
        return false;
    }
    std::string recovery;
    if (!recoverSave(target, recovery))
    {
        report.summaryMessage = recovery;
        return false;
    }
    const auto path = joinPath(directory, filename);
    auto temporaryPath = path;
    temporaryPath += ".tmp";
    std::ofstream out(temporaryPath, std::ios::binary | std::ios::trunc);
    if (!out)
    {
        report.summaryMessage = std::string("Could not open ") + filename + " for writing.";
        return false;
    }
    out << header << '\n';
    const int count = writeRows(out);
    out.close();
    if (!out)
    {
        std::filesystem::remove(temporaryPath, error);
        report.summaryMessage = std::string("I/O error writing ") + filename + ".";
        return false;
    }
    std::filesystem::rename(temporaryPath, path, error);
    if (error)
    {
        const std::string reason = error.message();
        std::filesystem::remove(temporaryPath, error);
        report.summaryMessage = std::string("Could not save ") + filename + ": " + reason;
        return false;
    }
    report.recordsSaved = count;
    report.summaryMessage = "Saved " + std::to_string(count) + " record(s) to " + filename + ".";
    return true;
}

bool isMissingCsv(const std::filesystem::path& path, const char* filename, PersistenceReport& report)
{
    std::error_code error;
    if (!std::filesystem::exists(path, error) && !error) return true;
    report.summaryMessage = std::string("Could not open ") + filename + " for reading.";
    return false;
}

const char* appointmentStatusToString(AppointmentStatus status)
{
    switch (status)
    {
    case AppointmentStatus::Waiting:   return "Waiting";
    case AppointmentStatus::Served:    return "Served";
    case AppointmentStatus::Cancelled: return "Cancelled";
    default:                           return "Waiting";
    }
}

bool parseAppointmentStatus(const std::string& raw, AppointmentStatus& outStatus)
{
    if (raw == "Waiting" || raw == "waiting" || raw == "0")
    {
        outStatus = AppointmentStatus::Waiting;
        return true;
    }
    if (raw == "Served" || raw == "served" || raw == "1")
    {
        outStatus = AppointmentStatus::Served;
        return true;
    }
    if (raw == "Cancelled" || raw == "cancelled" || raw == "2")
    {
        outStatus = AppointmentStatus::Cancelled;
        return true;
    }
    return false;
}

} // namespace

FileManager::FileManager(const std::string& dataDirectory)
    : dataDirectory_(dataDirectory.empty() ? "data" : dataDirectory)
{
}

FileManager::~FileManager() = default;

void FileManager::setDataDirectory(const std::string& dataDirectory)
{
    dataDirectory_ = dataDirectory.empty() ? "data" : dataDirectory;
}

const std::string& FileManager::getDataDirectory() const
{
    return dataDirectory_;
}

std::string FileManager::escapeCsvField(const std::string& field)
{
    bool needsQuotes = false;
    for (char ch : field)
    {
        if (ch == ',' || ch == '"' || ch == '\n' || ch == '\r')
        {
            needsQuotes = true;
            break;
        }
    }

    if (!needsQuotes)
    {
        return field;
    }

    std::string escaped;
    escaped.reserve(field.size() + 4);
    escaped.push_back('"');
    for (char ch : field)
    {
        if (ch == '"')
        {
            escaped.push_back('"');
        }
        escaped.push_back(ch);
    }
    escaped.push_back('"');
    return escaped;
}

int FileManager::parseCsvLine(const std::string& line, std::string* outFields, int maxFields)
{
    if (outFields == nullptr || maxFields <= 0)
    {
        return -1;
    }

    std::string cleaned = line;
    while (!cleaned.empty() && (cleaned.back() == '\r' || cleaned.back() == '\n'))
    {
        cleaned.pop_back();
    }

    int count = 0;
    std::size_t i = 0;
    const std::size_t n = cleaned.size();

    while (true)
    {
        if (count >= maxFields)
        {
            return -1;
        }

        std::string field;
        if (i < n && cleaned[i] == '"')
        {
            ++i;
            bool closed = false;
            while (i < n)
            {
                if (cleaned[i] == '"')
                {
                    if (i + 1 < n && cleaned[i + 1] == '"')
                    {
                        field.push_back('"');
                        i += 2;
                    }
                    else
                    {
                        ++i;
                        closed = true;
                        break;
                    }
                }
                else
                {
                    field.push_back(cleaned[i]);
                    ++i;
                }
            }
            if (!closed)
            {
                return -1;
            }
            if (i < n && cleaned[i] != ',')
            {
                return -1;
            }
        }
        else
        {
            while (i < n && cleaned[i] != ',')
            {
                if (cleaned[i] == '"')
                {
                    return -1;
                }
                field.push_back(cleaned[i]);
                ++i;
            }
        }

        outFields[count++] = field;
        if (i < n && cleaned[i] == ',')
        {
            ++i;
            continue;
        }
        break;
    }

    return count;
}

bool FileManager::loadPatients(PatientManager& patientManager, PersistenceReport& report)
{
    report = PersistenceReport{};
    patientManager.clear();
    lastError_.clear();

    const auto filePath = joinPath(dataDirectory_, "patients.csv");
    std::ifstream in(filePath, std::ios::binary);
    if (!in.is_open())
    {
        if (!isMissingCsv(filePath, "patients.csv", report)) return false;
        std::error_code ec;
        std::filesystem::create_directories(filePath.parent_path(), ec);
        std::ofstream createOut(filePath, std::ios::binary);
        if (createOut.is_open())
        {
            createOut << patientsHeader << '\n';
            createOut.close();
        }
        if (!createOut)
        {
            report.summaryMessage = "Could not initialize patients.csv.";
            return false;
        }
        report.missingFilesCreatedOrDefaulted = true;
        report.summaryMessage = "Initialized empty patients.csv.";
        return true;
    }

    std::string row;
    int rowNumber = 0;
    bool checkedHeader = false;

    while (readLogicalCsvRow(in, row))
    {
        ++rowNumber;
        if (row.empty())
        {
            continue;
        }

        std::string fields[6];
        const int colCount = parseCsvLine(row, fields, 6);
        if (!checkedHeader)
        {
            checkedHeader = true;
            if (colCount == 5 && fields[0] == "patientID" && fields[1] == "name")
            {
                continue;
            }
            // If file has no header row, process first line as data row
        }

        if (colCount != 5)
        {
            ++report.skippedInvalidRows;
            recordDiagnostic(report, "patients.csv", rowNumber, "Expected 5 CSV columns.");
            continue;
        }

        int id = 0;
        int age = 0;
        if (!parseStrictInt(fields[0], id) || id <= 0)
        {
            ++report.skippedInvalidRows;
            recordDiagnostic(report, "patients.csv", rowNumber, "Invalid positive integer patientID.");
            continue;
        }

        if (!parseStrictInt(fields[2], age) || age < 0 || age > 150)
        {
            ++report.skippedInvalidRows;
            recordDiagnostic(report, "patients.csv", rowNumber, "Age must be an integer between 0 and 150.");
            continue;
        }

        if (patientManager.patientExists(id))
        {
            ++report.skippedDuplicateIDs;
            recordDiagnostic(report, "patients.csv", rowNumber, "Duplicate patientID skipped.");
            continue;
        }

        PatientRecord rec;
        rec.patientID = id;
        rec.name = fields[1];
        rec.age = age;
        rec.contact = fields[3];
        rec.notes = fields[4];

        if (!patientManager.addPatient(rec))
        {
            ++report.skippedInvalidRows;
            recordDiagnostic(report, "patients.csv", rowNumber, patientManager.getLastError());
            continue;
        }

        ++report.recordsLoaded;
    }

    if (in.bad())
    {
        report.summaryMessage = "I/O error reading patients.csv.";
        return false;
    }
    report.summaryMessage = "Loaded " + std::to_string(report.recordsLoaded) + " patient(s) from patients.csv.";
    return true;
}

bool FileManager::savePatients(const PatientManager& patients, PersistenceReport& report) const
{
    return writeCsv(dataDirectory_, "patients.csv", patientsHeader, report,
        [&patients](std::ostream& out)
        {
            const int size = patients.getPatientCount();
            std::unique_ptr<PatientRecord[]> records(new PatientRecord[size]);
            const int count = patients.listPatients(records.get(), size);
            for (int i = 0; i < count; ++i)
            {
                const auto& patient = records[i];
                out << patient.patientID << ',' << escapeCsvField(patient.name) << ','
                    << patient.age << ',' << escapeCsvField(patient.contact) << ','
                    << escapeCsvField(patient.notes) << '\n';
            }
            return count;
        });
}

bool FileManager::previewSavedCsv(PreviewFile file, PreviewRow* rows, int limit,
                                  int& shown, int& total) const
{
    shown = total = 0;
    const char* filenames[] = {"patients.csv", "doctors.csv", "appointments.csv", "emergencies.csv"};
    const char* headers[] = {patientsHeader, doctorsHeader, appointmentsHeader, emergenciesHeader};
    const int columns[] = {5, 4, 4, 7};
    const int index = static_cast<int>(file);
    if (index < 0 || index >= 4 || !rows || limit < 0) return false;
    const auto path = joinPath(dataDirectory_, filenames[index]);
    std::error_code accessError;
    if (!fs::exists(path.parent_path(), accessError)) return !accessError;
    const DataLock lock(path.parent_path());
    if (!lock.acquired()) return false;
    std::ifstream input(path, std::ios::binary);
    if (!input)
    {
        std::error_code error;
        return !fs::exists(path, error) && !error;
    }

    std::string row;
    bool first = true;
    while (readLogicalCsvRow(input, row))
    {
        if (row.empty()) continue;
        const bool header = first && (row == headers[index] || row == std::string("\xEF\xBB\xBF") + headers[index]);
        first = false;
        if (header) continue;
        std::string fields[7];
        const int count = parseCsvLine(row, fields, 7);
        if (file == PreviewFile::Emergencies && fields[0] == "#last_assigned") continue;
        ++total;
        if (shown >= limit) continue;

        auto& entry = rows[shown++];
        entry.id = count > 0 ? fields[0] : "—";
        entry.details.clear();
        if (count != columns[index])
        {
            entry.details = "Malformed CSV row. Reload to see the diagnostic.";
            continue;
        }
        for (int i = 1; i < count; ++i)
        {
            if (i > 1) entry.details += "  |  ";
            for (char ch : fields[i]) entry.details += (ch == '\r' || ch == '\n') ? ' ' : ch;
        }
    }
    return !input.bad();
}

bool FileManager::loadAll(DepartmentGraph& graph, PatientManager& patients, DoctorManager& doctors,
                          AppointmentManager& appointments, EmergencyManager& emergencies,
                          PersistenceReport& outReport)
{
    outReport = PersistenceReport{};
    const auto target = fs::u8path(dataDirectory_);
    std::error_code directoryError;
    fs::create_directories(target, directoryError);
    if (directoryError)
    {
        outReport.summaryMessage = lastError_ = "Could not open the CSV data directory: " + directoryError.message();
        return false;
    }
    const DataLock lock(target);
    if (!lock.acquired())
    {
        outReport.summaryMessage = lastError_ = "Another MediCore operation is using the data directory. Try again.";
        return false;
    }
    std::string recovery;
    if (!recoverSave(target, recovery))
    {
        outReport.summaryMessage = lastError_ = recovery;
        return false;
    }
    outReport.summaryMessage = recovery;
    doctors.setDepartmentGraph(&graph);
    appointments.setPatientManager(&patients);
    emergencies.setPatientManager(&patients);
    emergencies.setDepartmentGraph(&graph);

    PersistenceReport report;
    const auto load = [&](auto reader, auto& module)
    {
        const bool ok = (this->*reader)(module, report);
        appendReport(outReport, report);
        if (!ok) lastError_ = report.summaryMessage;
        return ok;
    };
    const bool ok = load(&FileManager::loadDepartments, graph)
        && load(&FileManager::loadDepartmentEdges, graph)
        && load(&FileManager::loadPatients, patients)
        && load(&FileManager::loadDoctors, doctors)
        && load(&FileManager::loadAppointments, appointments)
        && load(&FileManager::loadEmergencies, emergencies);
    if (ok) lastError_.clear();
    return ok;
}

bool FileManager::saveAll(const DepartmentGraph& graph, const PatientManager& patients,
                          const DoctorManager& doctors, const AppointmentManager& appointments,
                          const EmergencyManager& emergencies, PersistenceReport& outReport)
{
    outReport = PersistenceReport{};
    namespace fs = std::filesystem;
    const fs::path target = fs::u8path(dataDirectory_);
    const fs::path staging = target / ".medicore-save";
    std::error_code error;
    fs::create_directories(target, error);
    if (error)
    {
        outReport.summaryMessage = lastError_ = "Could not open the CSV data directory: " + error.message();
        return false;
    }
    const DataLock lock(target);
    if (!lock.acquired())
    {
        outReport.summaryMessage = lastError_ = "Another MediCore operation is using the data directory. Try again.";
        return false;
    }
    std::string recovery;
    if (!recoverSave(target, recovery))
    {
        outReport.summaryMessage = lastError_ = recovery;
        return false;
    }
    if (!fs::create_directory(staging, error))
    {
        lastError_ = "Could not prepare Save All. Check the data directory and any existing .medicore-save folder.";
        outReport.summaryMessage = lastError_;
        return false;
    }
    std::ofstream owner(staging / "managed-v1", std::ios::binary);
    owner.close();
    if (!owner)
    {
        outReport.summaryMessage = lastError_ = "Could not create the Save All journal.";
        return false;
    }

    FileManager staged(staging.u8string());
    PersistenceReport report;
    const auto save = [&](auto writer, const auto& module)
    {
        const bool ok = (staged.*writer)(module, report);
        appendReport(outReport, report);
        if (!ok) lastError_ = report.summaryMessage;
        return ok;
    };
    bool ok = save(&FileManager::saveDepartments, graph)
        && save(&FileManager::saveDepartmentEdges, graph)
        && save(&FileManager::savePatients, patients)
        && save(&FileManager::saveDoctors, doctors)
        && save(&FileManager::saveAppointments, appointments)
        && save(&FileManager::saveEmergencies, emergencies);

    std::string originallyPresent(stateFileCount, '0');
    for (int i = 0; ok && i < stateFileCount; ++i)
    {
        const auto* filename = stateFiles[i];
        const fs::path original = target / filename;
        if (fs::exists(original, error))
        {
            originallyPresent[i] = '1';
            fs::copy_file(original, staging / (std::string(filename) + ".bak"), error);
        }
        if (error)
        {
            lastError_ = std::string("Could not back up ") + filename + ": " + error.message();
            ok = false;
        }
    }
    if (ok && !publishJournal(staging, "prepared", originallyPresent, error))
    {
        lastError_ = "Could not prepare the Save All journal: " + error.message();
        ok = false;
    }
    for (const auto* filename : stateFiles)
    {
        if (!ok) break;
        fs::rename(staging / filename, target / filename, error);
        if (error)
        {
            lastError_ = std::string("Could not replace ") + filename + ": " + error.message();
            ok = false;
        }
    }
    if (ok && !publishJournal(staging, "committed", "done", error))
    {
        lastError_ = "Could not commit the Save All journal: " + error.message();
        ok = false;
    }
    const bool cleaned = recoverSave(target, recovery);
    if (!ok)
    {
        outReport.recordsSaved = 0;
        outReport.summaryMessage = lastError_ + (cleaned ? "\nPrevious files kept." : "\n" + recovery);
    }
    else
    {
        lastError_.clear();
        if (!cleaned) outReport.summaryMessage += "\n" + recovery;
    }
    return ok;
}

bool FileManager::loadDoctors(DoctorManager& doctors, PersistenceReport& report)
{
    report = PersistenceReport{};
    const char* filename = "doctors.csv";
    const auto path = joinPath(dataDirectory_, filename);
    std::ifstream in(path, std::ios::binary);
    if (!in)
    {
        if (!isMissingCsv(path, filename, report)) return false;
        doctors.clear();
        report.missingFilesCreatedOrDefaulted = true;
        report.summaryMessage = "No saved doctors yet.";
        return true;
    }
    doctors.clear();
    return readCsvRows<4>(in, filename, doctorsHeader, report,
        [&doctors](const std::string* fields, std::string& error)
        {
            DoctorRecord doctor;
            if (!parseStrictInt(fields[0], doctor.doctorID) || doctor.doctorID < 0 ||
                !parseStrictInt(fields[3], doctor.departmentID))
            {
                error = "Invalid doctor ID or department ID.";
                return CsvRowResult::Invalid;
            }
            if (doctors.doctorExists(doctor.doctorID))
            {
                error = "Duplicate doctor ID.";
                return CsvRowResult::Duplicate;
            }
            doctor.name = fields[1];
            doctor.specialty = fields[2];
            if (doctors.addDoctor(doctor)) return CsvRowResult::Loaded;
            error = doctors.getLastError();
            return error == "Department ID is not registered."
                ? CsvRowResult::InvalidReference : CsvRowResult::Invalid;
        });
}

bool FileManager::saveDoctors(const DoctorManager& doctors, PersistenceReport& report) const
{
    return writeCsv(dataDirectory_, "doctors.csv", doctorsHeader, report,
        [&doctors](std::ostream& out)
        {
            const int count = doctors.getDoctorCount();
            std::unique_ptr<DoctorRecord[]> rows(new DoctorRecord[count]);
            const int length = doctors.listDoctors(rows.get(), count);
            for (int i = 0; i < length; ++i)
            {
                const DoctorRecord& doctor = rows[i];
                out << doctor.doctorID << ',' << escapeCsvField(doctor.name) << ','
                    << escapeCsvField(doctor.specialty) << ',' << doctor.departmentID << '\n';
            }
            return length;
        });
}

bool FileManager::loadAppointments(AppointmentManager& appointmentManager, PersistenceReport& report)
{
    report = PersistenceReport{};
    appointmentManager.clear();
    lastError_.clear();

    const auto filePath = joinPath(dataDirectory_, "appointments.csv");
    std::ifstream in(filePath, std::ios::binary);
    if (!in.is_open())
    {
        if (!isMissingCsv(filePath, "appointments.csv", report)) return false;
        std::error_code ec;
        std::filesystem::create_directories(filePath.parent_path(), ec);
        std::ofstream createOut(filePath, std::ios::binary);
        if (createOut.is_open())
        {
            createOut << appointmentsHeader << '\n';
            createOut.close();
        }
        if (!createOut)
        {
            report.summaryMessage = "Could not initialize appointments.csv.";
            return false;
        }
        report.missingFilesCreatedOrDefaulted = true;
        report.summaryMessage = "Initialized empty appointments.csv.";
        return true;
    }

    int seenCap = 128;
    int seenCount = 0;
    int* seenIds = new int[seenCap];

    int waitingCap = 128;
    int waitingCount = 0;
    Appointment* waitingRows = new Appointment[waitingCap];
    int* waitingLineNums = new int[waitingCap];

    std::string row;
    int rowNumber = 0;
    bool checkedHeader = false;

    while (readLogicalCsvRow(in, row))
    {
        ++rowNumber;
        if (row.empty())
        {
            continue;
        }

        std::string fields[5];
        const int colCount = parseCsvLine(row, fields, 5);
        if (!checkedHeader)
        {
            checkedHeader = true;
            if (colCount == 4 && fields[0] == "appointmentID" && fields[1] == "patientID")
            {
                continue;
            }
        }

        if (colCount != 4)
        {
            ++report.skippedInvalidRows;
            recordDiagnostic(report, "appointments.csv", rowNumber, "Expected 4 CSV columns.");
            continue;
        }

        int apptID = 0;
        int patientID = 0;
        int arrivalSeq = 0;
        AppointmentStatus status = AppointmentStatus::Waiting;

        if (!parseStrictInt(fields[0], apptID) || apptID <= 0)
        {
            ++report.skippedInvalidRows;
            recordDiagnostic(report, "appointments.csv", rowNumber, "Invalid positive integer appointmentID.");
            continue;
        }

        if (!parseStrictInt(fields[1], patientID) || patientID <= 0)
        {
            ++report.skippedInvalidRows;
            recordDiagnostic(report, "appointments.csv", rowNumber, "Invalid positive integer patientID.");
            continue;
        }

        if (!parseStrictInt(fields[2], arrivalSeq) || arrivalSeq <= 0)
        {
            ++report.skippedInvalidRows;
            recordDiagnostic(report, "appointments.csv", rowNumber, "Invalid positive integer arrivalSequence.");
            continue;
        }

        if (!parseAppointmentStatus(fields[3], status))
        {
            ++report.skippedInvalidRows;
            recordDiagnostic(report, "appointments.csv", rowNumber,
                             "Invalid appointment status (expected Waiting, Served, or Cancelled).");
            continue;
        }

        const PatientManager* patients = appointmentManager.getPatientManager();
        if (status == AppointmentStatus::Waiting && patients && !patients->patientExists(patientID))
        {
            ++report.skippedInvalidReferences;
            recordDiagnostic(report, "appointments.csv", rowNumber,
                             "Referenced patientID " + std::to_string(patientID) + " does not exist.");
            continue;
        }

        bool duplicateId = false;
        for (int i = 0; i < seenCount; ++i)
        {
            if (seenIds[i] == apptID)
            {
                duplicateId = true;
                break;
            }
        }
        if (duplicateId)
        {
            ++report.skippedDuplicateIDs;
            recordDiagnostic(report, "appointments.csv", rowNumber, "Duplicate appointmentID skipped.");
            continue;
        }

        if (seenCount >= seenCap)
        {
            const int nextCap = seenCap * 2;
            int* grown = new int[nextCap];
            for (int i = 0; i < seenCount; ++i)
            {
                grown[i] = seenIds[i];
            }
            delete[] seenIds;
            seenIds = grown;
            seenCap = nextCap;
        }
        seenIds[seenCount++] = apptID;

        Appointment appt;
        appt.appointmentID = apptID;
        appt.patientID = patientID;
        appt.arrivalSequence = arrivalSeq;
        appt.status = status;

        if (status == AppointmentStatus::Waiting)
        {
            if (waitingCount >= waitingCap)
            {
                const int nextCap = waitingCap * 2;
                Appointment* grownAppts = new Appointment[nextCap];
                int* grownLines = new int[nextCap];
                for (int i = 0; i < waitingCount; ++i)
                {
                    grownAppts[i] = waitingRows[i];
                    grownLines[i] = waitingLineNums[i];
                }
                delete[] waitingRows;
                delete[] waitingLineNums;
                waitingRows = grownAppts;
                waitingLineNums = grownLines;
                waitingCap = nextCap;
            }

            waitingRows[waitingCount] = appt;
            waitingLineNums[waitingCount] = rowNumber;
            ++waitingCount;
        }
        else
        {
            if (!appointmentManager.addLoadedHistoryAppointment(appt))
            {
                ++report.skippedInvalidRows;
                recordDiagnostic(report, "appointments.csv", rowNumber, appointmentManager.getLastError());
                continue;
            }
            ++report.recordsLoaded;
        }
    }

    // Stable insertion sort by arrivalSequence so FIFO waiting queue rebuilds in exact arrival order
    for (int i = 1; i < waitingCount; ++i)
    {
        const Appointment keyAppt = waitingRows[i];
        const int keyLine = waitingLineNums[i];
        int j = i - 1;
        while (j >= 0 && waitingRows[j].arrivalSequence > keyAppt.arrivalSequence)
        {
            waitingRows[j + 1] = waitingRows[j];
            waitingLineNums[j + 1] = waitingLineNums[j];
            --j;
        }
        waitingRows[j + 1] = keyAppt;
        waitingLineNums[j + 1] = keyLine;
    }

    for (int i = 0; i < waitingCount; ++i)
    {
        if (appointmentManager.enqueueLoadedAppointment(waitingRows[i]))
        {
            ++report.recordsLoaded;
        }
        else
        {
            ++report.skippedInvalidRows;
            recordDiagnostic(report, "appointments.csv", waitingLineNums[i], appointmentManager.getLastError());
        }
    }

    delete[] seenIds;
    delete[] waitingRows;
    delete[] waitingLineNums;

    if (in.bad())
    {
        report.summaryMessage = "I/O error reading appointments.csv.";
        return false;
    }
    report.summaryMessage = "Loaded " + std::to_string(appointmentManager.getQueuedCount()) +
                            " waiting appointment(s) from appointments.csv (" +
                            std::to_string(report.recordsLoaded) + " total record(s)).";
    return true;
}

bool FileManager::saveAppointments(const AppointmentManager& appointments, PersistenceReport& report) const
{
    return writeCsv(dataDirectory_, "appointments.csv", appointmentsHeader, report,
        [&appointments](std::ostream& out)
        {
            const int queued = appointments.getQueuedCount();
            const int history = appointments.getHistoryCount();
            std::unique_ptr<Appointment[]> records(new Appointment[queued + history]);
            const int waiting = appointments.listQueuedAppointments(records.get(), queued);
            const int count = waiting + appointments.listHistoryAppointments(records.get() + waiting, history);
            for (int i = 0; i < count; ++i)
            {
                const auto& appointment = records[i];
                out << appointment.appointmentID << ',' << appointment.patientID << ','
                    << appointment.arrivalSequence << ',' << appointmentStatusToString(appointment.status) << '\n';
            }
            return count;
        });
}

bool FileManager::loadEmergencies(EmergencyManager& emergencies, PersistenceReport& report)
{
    report = PersistenceReport{};
    const char* filename = "emergencies.csv";
    const auto path = joinPath(dataDirectory_, filename);
    std::ifstream in(path, std::ios::binary);
    if (!in)
    {
        if (!isMissingCsv(path, filename, report)) return false;
        emergencies.clear();
        report.missingFilesCreatedOrDefaulted = true;
        report.summaryMessage = "No saved emergency cases yet.";
        return true;
    }
    emergencies.clear();
    return readCsvRows<7>(in, filename, emergenciesHeader, report,
        [&emergencies](const std::string* fields, std::string& error)
        {
            if (fields[0] == "#last_assigned")
            {
                int lastID = 0;
                int lastIntake = 0;
                if (!parseStrictInt(fields[1], lastID) || !parseStrictInt(fields[2], lastIntake) ||
                    lastID < 0 || lastIntake < 0)
                {
                    error = "Invalid emergency ID counters.";
                    return CsvRowResult::Invalid;
                }
                emergencies.advanceSavedCounters(lastID, lastIntake);
                return CsvRowResult::Metadata;
            }
            EmergencyCase item;
            int category = 0;
            if (!parseStrictInt(fields[0], item.caseID) || !parseStrictInt(fields[1], item.patientID) ||
                !parseStrictInt(fields[2], category) || category < 0 || category > 4 ||
                !parseStrictInt(fields[3], item.priorityScore) || !parseStrictInt(fields[4], item.intakeSequence) ||
                (fields[5] != "Pending" && fields[5] != "0") ||
                !parseStrictInt(fields[6], item.destinationDeptID))
            {
                error = "Invalid emergency case fields. This file stores pending cases.";
                return CsvRowResult::Invalid;
            }
            item.demoCategory = static_cast<DemoEmergencyCategory>(category);
            if (emergencies.addLoadedCase(item)) return CsvRowResult::Loaded;
            error = emergencies.getLastError();
            if (error == "Duplicate emergency case ID or intake sequence.") return CsvRowResult::Duplicate;
            if (error == "Patient ID is not registered." || error == "Destination department ID is not registered.")
                return CsvRowResult::InvalidReference;
            return CsvRowResult::Invalid;
        });
}

bool FileManager::saveEmergencies(const EmergencyManager& emergencies, PersistenceReport& report) const
{
    return writeCsv(dataDirectory_, "emergencies.csv", emergenciesHeader, report,
        [&emergencies](std::ostream& out)
        {
            const int size = emergencies.getActiveCaseCount();
            std::unique_ptr<EmergencyCase[]> records(new EmergencyCase[size]);
            const int count = emergencies.listActiveCases(records.get(), size);
            for (int i = 0; i < count; ++i)
            {
                const auto& item = records[i];
                out << item.caseID << ',' << item.patientID << ',' << static_cast<int>(item.demoCategory) << ','
                    << item.priorityScore << ',' << item.intakeSequence << ",Pending," << item.destinationDeptID << '\n';
            }
            out << "#last_assigned," << emergencies.lastAssignedCaseID() << ','
                << emergencies.lastAssignedIntakeSequence() << ",,,,\n";
            return count;
        });
}

bool FileManager::loadDepartments(DepartmentGraph& graph, PersistenceReport& report)
{
    report = PersistenceReport{};
    const char* filename = "departments.csv";
    const auto path = joinPath(dataDirectory_, filename);
    std::ifstream in(path, std::ios::binary);
    if (!in)
    {
        if (!isMissingCsv(path, filename, report)) return false;
        graph.seedDefaultDepartments();
        report.recordsLoaded = graph.departmentCount();
        report.missingFilesCreatedOrDefaulted = true;
        report.summaryMessage = "Loaded seven default departments.";
        return true;
    }
    DepartmentGraph loaded;
    const bool read = readCsvRows<2>(in, filename, departmentsHeader, report,
        [&loaded](const std::string* fields, std::string& error)
        {
            Department department;
            if (!parseStrictInt(fields[0], department.departmentID) ||
                department.departmentID < 0 || department.departmentID >= DepartmentGraph::MAX_DEPARTMENTS)
            {
                error = "Department ID must be between 0 and 31.";
                return CsvRowResult::Invalid;
            }
            if (loaded.isValidDepartment(department.departmentID))
            {
                error = "Duplicate department ID.";
                return CsvRowResult::Duplicate;
            }
            department.name = fields[1];
            if (loaded.addDepartment(department)) return CsvRowResult::Loaded;
            error = "Department names must be non-empty and unique.";
            return CsvRowResult::Invalid;
        });
    if (!read) return false;
    Department departments[DepartmentGraph::MAX_DEPARTMENTS];
    const int count = loaded.collectDepartments(departments, DepartmentGraph::MAX_DEPARTMENTS);
    graph.clear();
    for (int i = 0; i < count; ++i) graph.addDepartment(departments[i]);
    return true;
}

bool FileManager::saveDepartments(const DepartmentGraph& graph, PersistenceReport& report) const
{
    return writeCsv(dataDirectory_, "departments.csv", departmentsHeader, report,
        [&graph](std::ostream& out)
        {
            Department rows[DepartmentGraph::MAX_DEPARTMENTS];
            const int count = graph.collectDepartments(rows, DepartmentGraph::MAX_DEPARTMENTS);
            for (int i = 0; i < count; ++i)
                out << rows[i].departmentID << ',' << escapeCsvField(rows[i].name) << '\n';
            return count;
        });
}

bool FileManager::loadDepartmentEdges(DepartmentGraph& graph, PersistenceReport& report)
{
    report = PersistenceReport{};
    const char* filename = "department_edges.csv";
    const auto path = joinPath(dataDirectory_, filename);
    std::ifstream in(path, std::ios::binary);
    if (!in && !isMissingCsv(path, filename, report)) return false;

    constexpr int capacity = DepartmentGraph::MAX_DEPARTMENTS;
    bool edges[capacity][capacity] = {};
    if (!in)
    {
        report.recordsLoaded = graph.seedDefaultEdges();
        report.missingFilesCreatedOrDefaulted = true;
        report.summaryMessage = "Loaded default department connections.";
        return true;
    }
    else
    {
        const bool read = readCsvRows<3>(in, filename, edgesHeader, report,
            [&graph, &edges](const std::string* fields, std::string& error)
            {
                int from = 0;
                int to = 0;
                if (!parseStrictInt(fields[0], from) || !parseStrictInt(fields[1], to) ||
                    (fields[2] != "0" && fields[2] != "1") || from == to)
                {
                    error = "Expected two different department IDs and bidirectional 0 or 1.";
                    return CsvRowResult::Invalid;
                }
                if (!graph.isValidDepartment(from) || !graph.isValidDepartment(to))
                {
                    error = "Edge references an unregistered department.";
                    return CsvRowResult::InvalidReference;
                }
                const bool bidirectional = fields[2] == "1";
                if (edges[from][to] && (!bidirectional || edges[to][from]))
                {
                    error = "Duplicate department connection.";
                    return CsvRowResult::Duplicate;
                }
                edges[from][to] = true;
                if (bidirectional) edges[to][from] = true;
                return CsvRowResult::Loaded;
            });
        if (!read) return false;
    }
    for (int from = 0; from < capacity; ++from)
    {
        for (int to = 0; to < capacity; ++to)
        {
            if (edges[from][to]) graph.addEdge(from, to, false);
            else if (graph.hasEdge(from, to)) graph.removeEdge(from, to, false);
        }
    }
    return true;
}

bool FileManager::saveDepartmentEdges(const DepartmentGraph& graph, PersistenceReport& report) const
{
    return writeCsv(dataDirectory_, "department_edges.csv", edgesHeader, report,
        [&graph](std::ostream& out)
        {
            int count = 0;
            for (int from = 0; from < DepartmentGraph::MAX_DEPARTMENTS; ++from)
            {
                for (int to = 0; to < DepartmentGraph::MAX_DEPARTMENTS; ++to)
                {
                    if (!graph.hasEdge(from, to)) continue;
                    const bool bidirectional = graph.hasEdge(to, from);
                    if (bidirectional && from > to) continue;
                    out << from << ',' << to << ',' << (bidirectional ? 1 : 0) << '\n';
                    ++count;
                }
            }
            return count;
        });
}

const std::string& FileManager::getLastError() const
{
    return lastError_;
}

} // namespace medicore
