#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <string>
#include <vector>

using namespace std;

struct Course {
    int id;
    string code;
    string title;
    vector<string> students;
};

struct ExperimentRow {
    string family;
    int V;
    string algorithm;
    double avgSlots;
    double stdSlots;
    double avgTimeUs;
    double stdTimeUs;
    double minTimeUs;
    double maxTimeUs;
};

vector<vector<int>> buildConflictGraph(const vector<Course>& courses);

int basicGreedyColoring(int V, const vector<vector<int>>& adj, vector<int>& slot);

int degreeOrderedGreedyColoring(int V, const vector<vector<int>>& adj, vector<int>& slot);

int backtrackingColoring(int V, const vector<vector<int>>& adj, vector<int>& bestSlot, int upperBound);

bool verifySchedule(int V, const vector<vector<int>>& adj, const vector<int>& slot);

void generateUniversityDataset(const string& filename, int numCourses, int numStudents, int coursesPerStudent);

bool loadCoursesFromFile(const string& filename, vector<Course>& courses);

void exportRoutineFiles(const string& algoName, const vector<Course>& courses, const vector<vector<int>>& adj, const vector<int>& slot, int totalSlots, double timeUs);

void runFullExperiments();

#endif
