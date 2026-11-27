#include "FileManager.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>

// ==========================================
// Local helpers
// ==========================================
namespace {

std::string trimCopy(const std::string& value) {
    const std::string whitespace = " \t\r\n";
    const std::string::size_type first = value.find_first_not_of(whitespace);
    if (first == std::string::npos) return std::string();
    const std::string::size_type last = value.find_last_not_of(whitespace);
    return value.substr(first, last - first + 1);
}

// Keeps the field delimiter out of the stored values.
std::string sanitize(const std::string& value) {
    std::string cleaned = value;
    for (char& c : cleaned) {
        if (c == '|' || c == '\n' || c == '\r') c = ' ';
    }
    return cleaned;
}

bool parseInt(const std::string& text, int& out) {
    const std::string trimmed = trimCopy(text);
    if (trimmed.empty()) return false;
    try {
        std::size_t consumed = 0;
        const int value = std::stoi(trimmed, &consumed);
        if (consumed != trimmed.size()) return false;
        out = value;
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool parseDouble(const std::string& text, double& out) {
    const std::string trimmed = trimCopy(text);
    if (trimmed.empty()) return false;
    try {
        std::size_t consumed = 0;
        const double value = std::stod(trimmed, &consumed);
        if (consumed != trimmed.size()) return false;
        out = value;
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

// The system writes pipe-delimited files, but hand-edited or exported
// files may use commas — accept both.
char detectDelimiter(const std::string& line) {
    if (line.find('|') != std::string::npos) return '|';
    if (line.find(',') != std::string::npos) return ',';
    return '|';
}

} // namespace

// ==========================================
// Part 5: Text-file persistence
// ==========================================
std::vector<std::string> FileManager::split(const std::string& line, char delimiter) {
    std::vector<std::string> fields;
    std::string field;
    std::istringstream stream(line);
    while (std::getline(stream, field, delimiter)) {
        fields.push_back(field);
    }
    if (!line.empty() && line.back() == delimiter) {
        fields.emplace_back();
    }
    return fields;
}

void FileManager::saveStudents(const StudentLinkedList& list) {
    std::ofstream out(studentFile, std::ios::trunc);
    if (!out.is_open()) return;

    // studentID|firstName|lastName|age|gender|course|yearLevel|section
    for (const auto& s : list.getAllStudents()) {
        out << sanitize(s.studentID) << '|'
            << sanitize(s.firstName) << '|'
            << sanitize(s.lastName) << '|'
            << s.age << '|'
            << sanitize(s.gender) << '|'
            << sanitize(s.course) << '|'
            << s.yearLevel << '|'
            << sanitize(s.section) << '\n';
    }
}

void FileManager::loadStudents(StudentLinkedList& list) {
    list.clear();

    std::ifstream in(studentFile);
    if (!in.is_open()) return;

    std::string line;
    while (std::getline(in, line)) {
        const std::string trimmed = trimCopy(line);
        if (trimmed.empty()) continue;

        const std::vector<std::string> f = split(trimmed, detectDelimiter(trimmed));
        if (f.size() < 8) continue;

        int age = 0;
        int yearLevel = 1;
        if (!parseInt(f[3], age)) age = 0;
        if (!parseInt(f[6], yearLevel)) yearLevel = 1;

        const std::string id = trimCopy(f[0]);
        if (id.empty()) continue;

        Student s(id,
                  trimCopy(f[1]),
                  trimCopy(f[2]),
                  age,
                  trimCopy(f[4]),
                  trimCopy(f[5]),
                  yearLevel,
                  trimCopy(f[7]));
        list.insertStudent(s); // Guards against duplicate IDs in the file
    }
}

void FileManager::saveSubjects(const std::vector<Subject>& subjects) {
    std::ofstream out(subjectFile, std::ios::trunc);
    if (!out.is_open()) return;

    // subjectCode|subjectName|description|units
    for (const auto& sub : subjects) {
        out << sanitize(sub.subjectCode) << '|'
            << sanitize(sub.subjectName) << '|'
            << sanitize(sub.description) << '|'
            << sub.units << '\n';
    }
}

void FileManager::loadSubjects(std::vector<Subject>& subjects) {
    subjects.clear();

    std::ifstream in(subjectFile);
    if (!in.is_open()) return;

    std::string line;
    while (std::getline(in, line)) {
        const std::string trimmed = trimCopy(line);
        if (trimmed.empty()) continue;

        const std::vector<std::string> f = split(trimmed, detectDelimiter(trimmed));
        if (f.size() < 4) continue;

        const std::string code = trimCopy(f[0]);
        if (code.empty()) continue;

        int units = 0;
        if (!parseInt(f[3], units)) units = 0;

        subjects.emplace_back(code,
                              trimCopy(f[1]),
                              trimCopy(f[2]),
                              units);
    }
}

void FileManager::saveGrades(const std::vector<Grade>& grades) {
    std::ofstream out(gradeFile, std::ios::trunc);
    if (!out.is_open()) return;

    // studentID|subjectCode|gradeValue|units
    for (const auto& g : grades) {
        out << sanitize(g.studentID) << '|'
            << sanitize(g.subjectCode) << '|'
            << g.gradeValue << '|'
            << g.units << '\n';
    }
}

void FileManager::loadGrades(std::vector<Grade>& grades) {
    grades.clear();

    std::ifstream in(gradeFile);
    if (!in.is_open()) return;

    std::string line;
    while (std::getline(in, line)) {
        const std::string trimmed = trimCopy(line);
        if (trimmed.empty()) continue;

        const std::vector<std::string> f = split(trimmed, detectDelimiter(trimmed));
        if (f.size() < 3) continue;

        const std::string studentID = trimCopy(f[0]);
        const std::string subjectCode = trimCopy(f[1]);
        if (studentID.empty() || subjectCode.empty()) continue;

        double gradeValue = 0.0;
        if (!parseDouble(f[2], gradeValue)) gradeValue = 0.0;

        int units = 0;
        if (f.size() >= 4 && !parseInt(f[3], units)) units = 0;

        grades.emplace_back(studentID, subjectCode, gradeValue, units);
    }
}

// ==========================================
// Part 6.11: Report Card Export
// ==========================================
bool FileManager::exportReportCard(const std::string& filename, const std::string& content) {
    if (filename.empty()) return false;

    std::ofstream out(filename, std::ios::trunc);
    if (!out.is_open()) return false;

    out << content;
    return out.good();
}
