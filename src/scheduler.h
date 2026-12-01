#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <string>
#include <vector>

using namespace std;

// Data structure to store individual course details and enrolled students
struct Course {
    int id;
    string code;
    string title;
    vector<string> students;
};

// Data structure to hold experimental benchmark metrics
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

// Builds the conflict adjacency list from course enrollment data
vector<vector<int>> buildConflictGraph(const vector<Course>& courses);

// Schedules exams using basic sequential greedy coloring
int basicGreedyColoring(int V, const vector<vector<int>>& adj, vector<int>& slot);

// Schedules exams by prioritizing high-conflict courses first
int degreeOrderedGreedyColoring(int V, const vector<vector<int>>& adj, vector<int>& slot);

// Finds the exact minimum exam slots using recursive backtracking
int backtrackingColoring(int V, const vector<vector<int>>& adj, vector<int>& bestSlot, int upperBound);

// Verifies that no two conflicting courses share the same exam slot
bool verifySchedule(int V, const vector<vector<int>>& adj, const vector<int>& slot);

// Generates synthetic university course registration data
void generateUniversityDataset(const string& filename, int numCourses, int numStudents, int coursesPerStudent);

// Loads course and student records from a text file
bool loadCoursesFromFile(const string& filename, vector<Course>& courses);

// Exports the generated exam routine to TXT and CSV files
void exportRoutineFiles(const string& algoName, const vector<Course>& courses, const vector<vector<int>>& adj, const vector<int>& slot, int totalSlots, double timeUs);

// Runs multi-trial experiments across three input families and generates SVG plots
void runFullExperiments();

#endif
