#include "scheduler.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <random>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <algorithm>

using namespace std;

// creates university course registration file with intake and retake overlaps
void generateUniversityDataset(const string& filename, int numCourses, int numStudents, int coursesPerStudent) {
    mt19937 rng(2026);
    vector<vector<string>> courseRoster(numCourses);

    int intakes = max(1, numCourses / 5);
    uniform_int_distribution<int> intakeDist(0, intakes - 1);
    uniform_int_distribution<int> courseDist(0, numCourses - 1);
    uniform_real_distribution<double> retakeProb(0.0, 1.0);

    for (int s = 1; s <= numStudents; s++) {
        ostringstream sid;
        sid << "2026" << setw(4) << setfill('0') << s;
        string studentId = sid.str();

        int primaryIntake = intakeDist(rng);
        vector<int> chosen;

        for (int k = 0; k < coursesPerStudent; k++) {
            int cId = -1;
            if (retakeProb(rng) < 0.80) {
                int start = primaryIntake * 5;
                int end = min(numCourses - 1, start + 4);
                uniform_int_distribution<int> localDist(start, end);
                cId = localDist(rng);
            } else {
                cId = courseDist(rng);
            }

            if (find(chosen.begin(), chosen.end(), cId) == chosen.end()) {
                chosen.push_back(cId);
                courseRoster[cId].push_back(studentId);
            }
        }
    }

    ofstream fout(filename);
    fout << numCourses << "\n";
    for (int i = 0; i < numCourses; i++) {
        int codeNum = 101 + (i * 2);
        fout << "CSE" << codeNum << " Course_" << (i + 1) << " " << courseRoster[i].size();
        for (const string& st : courseRoster[i]) {
            fout << " " << st;
        }
        fout << "\n";
    }
    fout.close();
}

// Reads course details and enrolled student IDs from the given input file
bool loadCoursesFromFile(const string& filename, vector<Course>& courses) {
    ifstream fin(filename);
    if (!fin.is_open()) return false;

    int V;
    if (!(fin >> V)) return false;

    courses.clear();
    courses.resize(V);
    for (int i = 0; i < V; i++) {
        int studentCount;
        fin >> courses[i].code >> courses[i].title >> studentCount;
        courses[i].id = i;
        courses[i].students.resize(studentCount);
        for (int j = 0; j < studentCount; j++) {
            fin >> courses[i].students[j];
        }
    }
    fin.close();
    return true;
}

// Writes the clash-free exam timetable to both TXT and CSV result files
void exportRoutineFiles(const string& algoName, const vector<Course>& courses, const vector<vector<int>>& adj, const vector<int>& slot, int totalSlots, double timeUs) {
    int V = (int)courses.size();
    bool valid = verifySchedule(V, adj, slot);

    ofstream txt("results/exam_routine.txt", ios::app);
    txt << "============================================================\n";
    txt << "Algorithm        : " << algoName << "\n";
    txt << "Total Courses    : " << V << "\n";
    txt << "Exam Slots Used  : " << totalSlots << "\n";
    txt << "Execution Time   : " << fixed << setprecision(2) << timeUs << " microseconds\n";
    txt << "Conflict Audit   : " << (valid ? "VERIFIED (0 Student Clashes)" : "FAILED") << "\n";
    txt << "------------------------------------------------------------\n";

    for (int s = 0; s < totalSlots; s++) {
        txt << "Slot " << setw(2) << (s + 1) << " : ";
        bool first = true;
        for (int i = 0; i < V; i++) {
            if (slot[i] == s) {
                if (!first) txt << ", ";
                txt << courses[i].code << " (" << courses[i].students.size() << " std)";
                first = false;
            }
        }
        txt << "\n";
    }
    txt << "============================================================\n\n";
    txt.close();

    ofstream csv("results/exam_routine.csv", ios::app);
    for (int i = 0; i < V; i++) {
        csv << algoName << "," << courses[i].code << "," << courses[i].title << ","
            << courses[i].students.size() << "," << adj[i].size() << "," << (slot[i] + 1) << "\n";
    }
    csv.close();
}

// Creates synthetic conflict graphs for Sparse, Structured, and Dense input families
static vector<vector<int>> generateSyntheticGraph(int V, int family, mt19937& rng) {
    vector<vector<int>> adj(V);
    uniform_real_distribution<double> dist(0.0, 1.0);

    for (int i = 0; i < V; i++) {
        for (int j = i + 1; j < V; j++) {
            double prob = 0.0;
            if (family == 1) {
                prob = 0.15;
            } else if (family == 2) {
                bool sameIntake = (i / 6) == (j / 6);
                prob = sameIntake ? 0.65 : 0.12;
            } else {
                prob = 0.75;
            }

            if (dist(rng) < prob) {
                adj[i].push_back(j);
                adj[j].push_back(i);
            }
        }
    }
    return adj;
}

// Calculates the arithmetic mean of a list of trial measurements
static double computeMean(const vector<double>& vals) {
    double sum = 0.0;
    for (double v : vals) sum += v;
    return sum / vals.size();
}

// Calculates the standard deviation across multiple experimental trials
static double computeStdDev(const vector<double>& vals, double mean) {
    double sqSum = 0.0;
    for (double v : vals) sqSum += (v - mean) * (v - mean);
    return sqrt(sqSum / vals.size());
}

// Renders a labeled SVG line chart comparing all three coloring algorithms
static void generateSVGPlot(const string& filename, const string& title, const string& yLabel, const vector<int>& sizes, const vector<double>& yBasic, const vector<double>& yDeg, const vector<double>& yBT) {
    ofstream svg(filename);
    int width = 820, height = 500;
    int left = 95, right = 750, top = 70, bottom = 420;
    int plotW = right - left;
    int plotH = bottom - top;

    double maxY = 1.0;
    for (double v : yBasic) maxY = max(maxY, v);
    for (double v : yDeg) maxY = max(maxY, v);
    for (double v : yBT) if (v > 0) maxY = max(maxY, v);
    maxY *= 1.15;

    svg << "<svg xmlns='http://www.w3.org/2000/svg' width='" << width << "' height='" << height << "'>\n";
    svg << "<rect width='100%' height='100%' fill='white'/>\n";
    svg << "<text x='" << (width / 2) << "' y='35' text-anchor='middle' font-family='Arial' font-size='18' font-weight='bold'>" << title << "</text>\n";

    svg << "<line x1='" << left << "' y1='" << top << "' x2='" << left << "' y2='" << bottom << "' stroke='black' stroke-width='2'/>\n";
    svg << "<line x1='" << left << "' y1='" << bottom << "' x2='" << right << "' y2='" << bottom << "' stroke='black' stroke-width='2'/>\n";

    int gridLines = 5;
    for (int g = 0; g <= gridLines; g++) {
        double val = (maxY * g) / gridLines;
        int yPos = bottom - (int)((plotH * g) / gridLines);
        svg << "<line x1='" << left << "' y1='" << yPos << "' x2='" << right << "' y2='" << yPos << "' stroke='#e0e0e0' stroke-width='1'/>\n";
        svg << "<text x='" << (left - 10) << "' y='" << (yPos + 4) << "' text-anchor='end' font-family='Arial' font-size='12'>" << fixed << setprecision(1) << val << "</text>\n";
    }

    int n = (int)sizes.size();
    for (int i = 0; i < n; i++) {
        int xPos = left + (plotW * i) / max(1, n - 1);
        svg << "<line x1='" << xPos << "' y1='" << bottom << "' x2='" << xPos << "' y2='" << (bottom + 6) << "' stroke='black' stroke-width='1.5'/>\n";
        svg << "<text x='" << xPos << "' y='" << (bottom + 22) << "' text-anchor='middle' font-family='Arial' font-size='12'>" << sizes[i] << "</text>\n";
    }

    svg << "<text x='" << ((left + right) / 2) << "' y='470' text-anchor='middle' font-family='Arial' font-size='14' font-weight='bold'>Number of Courses (V)</text>\n";
    svg << "<text x='25' y='" << ((top + bottom) / 2) << "' text-anchor='middle' font-family='Arial' font-size='14' font-weight='bold' transform='rotate(-90 25," << ((top + bottom) / 2) << ")'>" << yLabel << "</text>\n";

    auto drawSeries = [&](const vector<double>& yVals, const string& color) {
        ostringstream pts;
        for (int i = 0; i < n; i++) {
            if (yVals[i] < 0) continue;
            int xPos = left + (plotW * i) / max(1, n - 1);
            int yPos = bottom - (int)((yVals[i] / maxY) * plotH);
            pts << xPos << "," << yPos << " ";
            svg << "<circle cx='" << xPos << "' cy='" << yPos << "' r='4' fill='" << color << "'/>\n";
        }
        svg << "<polyline fill='none' stroke='" << color << "' stroke-width='2.5' points='" << pts.str() << "'/>\n";
    };

    drawSeries(yBasic, "#d9534f");
    drawSeries(yDeg, "#0275d8");
    drawSeries(yBT, "#5cb85c");

    svg << "<rect x='530' y='80' width='205' height='85' fill='#f9f9f9' stroke='#cccccc'/>\n";
    svg << "<line x1='540' y1='100' x2='565' y2='100' stroke='#d9534f' stroke-width='3'/><text x='575' y='104' font-family='Arial' font-size='12'>Basic Greedy</text>\n";
    svg << "<line x1='540' y1='125' x2='565' y2='125' stroke='#0275d8' stroke-width='3'/><text x='575' y='129' font-family='Arial' font-size='12'>Degree-Ordered Greedy</text>\n";
    svg << "<line x1='540' y1='150' x2='565' y2='150' stroke='#5cb85c' stroke-width='3'/><text x='575' y='154' font-family='Arial' font-size='12'>Backtracking (V &lt;= 16)</text>\n";

    svg << "</svg>\n";
    svg.close();
}

// Executes 10-trial benchmarks across 3 input families and exports CSV and SVG plots
void runFullExperiments() {
    ofstream fout("results/benchmark_results.csv");
    fout << "InputFamily,Courses(V),Algorithm,AvgSlots,StdSlots,AvgTime(us),StdTime(us),MinTime(us),MaxTime(us)\n";

    vector<string> familyNames = {"", "Random_Sparse", "Structured_Intake", "Dense_WorstCase"};
    vector<int> sizes = {8, 12, 16, 32, 64, 128, 256};
    int trials = 10;
    mt19937 rng(42);

    vector<double> structTimeBasic, structTimeDeg, structTimeBT;
    vector<double> structSlotsBasic, structSlotsDeg, structSlotsBT;

    cout << "\nRunning 10 trials per size across 3 Input Families...\n";
    cout << left << setw(19) << "Input Family"
         << setw(7) << "V"
         << setw(22) << "Algorithm"
         << setw(14) << "Avg Slots"
         << setw(16) << "Avg Time(us)"
         << setw(14) << "StdDev(us)" << "\n";
    cout << string(92, '-') << "\n";

    for (int fam = 1; fam <= 3; fam++) {
        for (int V : sizes) {
            vector<double> tBasic(trials), tDeg(trials), tBT(trials);
            vector<double> sBasic(trials), sDeg(trials), sBT(trials);

            for (int t = 0; t < trials; t++) {
                vector<vector<int>> adj = generateSyntheticGraph(V, fam, rng);
                vector<int> slot;

                auto start1 = chrono::high_resolution_clock::now();
                int c1 = basicGreedyColoring(V, adj, slot);
                auto end1 = chrono::high_resolution_clock::now();
                tBasic[t] = chrono::duration<double, micro>(end1 - start1).count();
                sBasic[t] = c1;

                auto start2 = chrono::high_resolution_clock::now();
                int c2 = degreeOrderedGreedyColoring(V, adj, slot);
                auto end2 = chrono::high_resolution_clock::now();
                tDeg[t] = chrono::duration<double, micro>(end2 - start2).count();
                sDeg[t] = c2;

                if (V <= 16) {
                    auto start3 = chrono::high_resolution_clock::now();
                    int c3 = backtrackingColoring(V, adj, slot, c2);
                    auto end3 = chrono::high_resolution_clock::now();
                    tBT[t] = chrono::duration<double, micro>(end3 - start3).count();
                    sBT[t] = c3;
                }
            }

            double mTB = computeMean(tBasic), sdTB = computeStdDev(tBasic, mTB);
            double minTB = *min_element(tBasic.begin(), tBasic.end());
            double maxTB = *max_element(tBasic.begin(), tBasic.end());
            double mSB = computeMean(sBasic), sdSB = computeStdDev(sBasic, mSB);

            double mTD = computeMean(tDeg), sdTD = computeStdDev(tDeg, mTD);
            double minTD = *min_element(tDeg.begin(), tDeg.end());
            double maxTD = *max_element(tDeg.begin(), tDeg.end());
            double mSD = computeMean(sDeg), sdSD = computeStdDev(sDeg, mSD);

            cout << left << setw(19) << familyNames[fam] << setw(7) << V
                 << setw(22) << "Basic_Greedy" << setw(14) << fixed << setprecision(2) << mSB
                 << setw(16) << mTB << setw(14) << sdTB << "\n";
            fout << familyNames[fam] << "," << V << ",Basic_Greedy," << mSB << "," << sdSB << "," << mTB << "," << sdTB << "," << minTB << "," << maxTB << "\n";

            cout << left << setw(19) << familyNames[fam] << setw(7) << V
                 << setw(22) << "Degree_Greedy" << setw(14) << fixed << setprecision(2) << mSD
                 << setw(16) << mTD << setw(14) << sdTD << "\n";
            fout << familyNames[fam] << "," << V << ",Degree_Greedy," << mSD << "," << sdSD << "," << mTD << "," << sdTD << "," << minTD << "," << maxTD << "\n";

            if (V <= 16) {
                double mTBT = computeMean(tBT), sdTBT = computeStdDev(tBT, mTBT);
                double minTBT = *min_element(tBT.begin(), tBT.end());
                double maxTBT = *max_element(tBT.begin(), tBT.end());
                double mSBT = computeMean(sBT), sdSBT = computeStdDev(sBT, mSBT);

                cout << left << setw(19) << familyNames[fam] << setw(7) << V
                     << setw(22) << "Backtracking_Exact" << setw(14) << fixed << setprecision(2) << mSBT
                     << setw(16) << mTBT << setw(14) << sdTBT << "\n";
                fout << familyNames[fam] << "," << V << ",Backtracking_Exact," << mSBT << "," << sdSBT << "," << mTBT << "," << sdTBT << "," << minTBT << "," << maxTBT << "\n";

                if (fam == 2) {
                    structTimeBT.push_back(mTBT);
                    structSlotsBT.push_back(mSBT);
                }
            } else if (fam == 2) {
                structTimeBT.push_back(-1.0);
                structSlotsBT.push_back(-1.0);
            }

            if (fam == 2) {
                structTimeBasic.push_back(mTB);
                structTimeDeg.push_back(mTD);
                structSlotsBasic.push_back(mSB);
                structSlotsDeg.push_back(mSD);
            }
        }
    }

    fout.close();

    generateSVGPlot(
        "results/plot_runtime_vs_size.svg",
        "Execution Time vs Number of Courses (Structured Intake Family)",
        "Avg Execution Time (microseconds)",
        sizes,
        structTimeBasic,
        structTimeDeg,
        structTimeBT
    );

    generateSVGPlot(
        "results/plot_slots_vs_size.svg",
        "Total Exam Slots Used vs Number of Courses (Structured Intake Family)",
        "Average Exam Slots Required",
        sizes,
        structSlotsBasic,
        structSlotsDeg,
        structSlotsBT
    );

    cout << "\nSaved CSV metrics to: results/benchmark_results.csv\n";
    cout << "Saved SVG Plot 1 to : results/plot_runtime_vs_size.svg\n";
    cout << "Saved SVG Plot 2 to : results/plot_slots_vs_size.svg\n";
}
