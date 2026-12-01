#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <string>
#include <vector>

struct Course {
    int id;
    std::string code;
    std::string title;
    std::vector<std::string> students;
};

struct ExperimentRow {
    std::string family;
    int V;
    std::string algorithm;
    double avgSlots;
    double stdSlots;
    double avgTimeUs;
    double stdTimeUs;
    double minTimeUs;
    double maxTimeUs;
};

std::vector<std::vector<int>> buildConflictGraph(const std::vector<Course>& courses);

int basicGreedyColoring(int V, const std::vector<std::vector<int>>& adj, std::vector<int>& slot);

int degreeOrderedGreedyColoring(int V, const std::vector<std::vector<int>>& adj, std::vector<int>& slot);

int backtrackingColoring(int V, const std::vector<std::vector<int>>& adj, std::vector<int>& bestSlot, int upperBound);

bool verifySchedule(int V, const std::vector<std::vector<int>>& adj, const std::vector<int>& slot);

void generateUniversityDataset(const std::string& filename, int numCourses, int numStudents, int coursesPerStudent);

bool loadCoursesFromFile(const std::string& filename, std::vector<Course>& courses);

void exportRoutineFiles(const std::string& algoName, const std::vector<Course>& courses, const std::vector<std::vector<int>>& adj, const std::vector<int>& slot, int totalSlots, double timeUs);

void runFullExperiments();

#endif
