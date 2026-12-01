#include "scheduler.h"
#include <iostream>
#include <fstream>
#include <chrono>
#include <iomanip>

using namespace std;

// Runs the complete conflict graph construction, coloring algorithms, and file export pipeline
void executeSchedulingPipeline(const string& datasetPath, bool includeBacktracking) {
    vector<Course> courses;
    if (!loadCoursesFromFile(datasetPath, courses)) {
        cout << "Error: Could not load dataset from " << datasetPath << "\n";
        return;
    }

    // Builds the conflict adjacency list and calculates graph statistics
    int V = (int)courses.size();
    vector<vector<int>> adj = buildConflictGraph(courses);

    int totalEdges = 0;
    int maxDegree = 0;
    for (int i = 0; i < V; i++) {
        int deg = (int)adj[i].size();
        totalEdges += deg;
        if (deg > maxDegree) maxDegree = deg;
    }
    totalEdges /= 2;

    cout << "\n--- Conflict Graph Summary ---\n";
    cout << "Courses (Vertices V)       : " << V << "\n";
    cout << "Conflict Pairs (Edges E)   : " << totalEdges << "\n";
    cout << "Max Conflicts on 1 Course  : " << maxDegree << "\n\n";

    // Initializes clean output TXT and CSV files for the new schedule
    ofstream clearTxt("results/exam_routine.txt");
    clearTxt.close();
    ofstream clearCsv("results/exam_routine.csv");
    clearCsv << "Algorithm,CourseCode,CourseTitle,EnrolledStudents,ConflictDegree,AssignedExamSlot\n";
    clearCsv.close();

    // Executes Basic Greedy Coloring and measures execution time
    vector<int> slotBasic;
    auto t1 = chrono::high_resolution_clock::now();
    int slotsBasic = basicGreedyColoring(V, adj, slotBasic);
    auto t2 = chrono::high_resolution_clock::now();
    double timeBasic = chrono::duration<double, micro>(t2 - t1).count();
    exportRoutineFiles("Basic_Greedy", courses, adj, slotBasic, slotsBasic, timeBasic);

    // Executes Degree-Ordered Greedy Coloring and measures execution time
    vector<int> slotDeg;
    auto t3 = chrono::high_resolution_clock::now();
    int slotsDeg = degreeOrderedGreedyColoring(V, adj, slotDeg);
    auto t4 = chrono::high_resolution_clock::now();
    double timeDeg = chrono::duration<double, micro>(t4 - t3).count();
    exportRoutineFiles("Degree_Ordered_Greedy", courses, adj, slotDeg, slotsDeg, timeDeg);

    // Displays comparison table for the greedy scheduling approaches
    cout << left << setw(26) << "Algorithm"
         << setw(14) << "Exam Slots"
         << setw(18) << "Time (us)"
         << "Conflict Status\n";
    cout << string(74, '-') << "\n";
    cout << left << setw(26) << "Basic Greedy"
         << setw(14) << slotsBasic
         << setw(18) << fixed << setprecision(2) << timeBasic
         << (verifySchedule(V, adj, slotBasic) ? "0 Clashes (Valid)" : "Invalid") << "\n";
    cout << left << setw(26) << "Degree-Ordered Greedy"
         << setw(14) << slotsDeg
         << setw(18) << fixed << setprecision(2) << timeDeg
         << (verifySchedule(V, adj, slotDeg) ? "0 Clashes (Valid)" : "Invalid") << "\n";

    // Executes exact Backtracking Coloring when the course count is small enough
    if (includeBacktracking && V <= 18) {
        vector<int> slotBT;
        auto t5 = chrono::high_resolution_clock::now();
        int slotsBT = backtrackingColoring(V, adj, slotBT, slotsDeg);
        auto t6 = chrono::high_resolution_clock::now();
        double timeBT = chrono::duration<double, micro>(t6 - t5).count();
        exportRoutineFiles("Backtracking_Exact", courses, adj, slotBT, slotsBT, timeBT);

        cout << left << setw(26) << "Backtracking (Exact)"
             << setw(14) << slotsBT
             << setw(18) << fixed << setprecision(2) << timeBT
             << (verifySchedule(V, adj, slotBT) ? "0 Clashes (Valid)" : "Invalid") << "\n";
    } else if (includeBacktracking) {
        cout << "Backtracking skipped (V > 18 exceeds polynomial time budget).\n";
    }

    cout << "\nFull exam routine exported to:\n";
    cout << "  - results/exam_routine.txt\n";
    cout << "  - results/exam_routine.csv\n";
}

// Main interactive console menu for dataset generation, scheduling, and benchmarking
int main() {
    while (true) {
        cout << "\n======================================================\n";
        cout << "  CSE 232: University Exam & Routine Conflict Scheduler\n";
        cout << "======================================================\n";
        cout << "1. Generate University Registration Dataset & Schedule Routine\n";
        cout << "2. Load Custom Course Dataset File & Schedule Routine\n";
        cout << "3. Run Full Experimental Evaluation (3 Families + CSV + SVG Plots)\n";
        cout << "4. Exit\n";
        cout << "Enter choice: ";

        int choice;
        if (!(cin >> choice)) break;

        // Option 1: Generates a new synthetic dataset and builds its exam schedule
        if (choice == 1) {
            int numCourses, numStudents, coursesPerStudent;
            cout << "Enter total number of courses (e.g., 16 or 45): ";
            cin >> numCourses;
            cout << "Enter total number of students (e.g., 120 or 500): ";
            cin >> numStudents;
            cout << "Enter courses per student (e.g., 4 or 5): ";
            cin >> coursesPerStudent;

            string path = "data/university_courses.txt";
            generateUniversityDataset(path, numCourses, numStudents, coursesPerStudent);
            cout << "Dataset generated at: " << path << "\n";
            executeSchedulingPipeline(path, true);
        }
        // Option 2: Loads an existing dataset file from disk and builds its schedule
        else if (choice == 2) {
            string path;
            cout << "Enter dataset file path (e.g., data/sample_courses.txt): ";
            cin >> path;
            executeSchedulingPipeline(path, true);
        }
        // Option 3: Runs the multi-trial benchmark suite across three input families
        else if (choice == 3) {
            runFullExperiments();
        }
        // Option 4: Exits the application
        else if (choice == 4) {
            break;
        } else {
            cout << "Invalid choice.\n";
        }
    }
    return 0;
}
