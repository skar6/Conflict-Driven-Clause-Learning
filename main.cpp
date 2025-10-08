#include "cdcl.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <unordered_set>


vector<vector<int>> readCNF(const string& filename) {
    ifstream infile(filename);
    if(!infile) {
        cerr << "Error: Could not open " << filename << "\n";
        exit(1);
    }
    
    vector<vector<int>> cnf;
    vector<int> clause;
    string line;
    int numVars = 0, numClauses = 0;

    while(getline(infile, line)) {
        if(line.empty()) continue;
        if(line[0] == 'c') continue;
        if(line[0] == 'p') {
            break;
        }
    }

    int lit;
    while (infile >> lit) {
        if (lit == 0) {
            cnf.push_back(clause);
            clause.clear();
        } else {
            clause.push_back(lit);
        }
    }

    cout << "Parsed CNF clauses:\n";
    for (size_t i = 0; i < cnf.size(); i++) {
        cout << "Clause " << i+1 << ": ";
        for (int lit : cnf[i]) {
            cout << lit << " ";
        }
        cout << "\n";
    }

    return cnf;

}

 int main(int argc, char* argv[]) {
    if (argc < 2) {
        cerr << "Usage: " << argv[0] << " <cnf-file>\n";
        return 1;
    }
    vector<int> conflictClause1;
    // Read CNF file
    vector<vector<int>> cnf = readCNF(argv[1]);

    // Collect all variables (unique, no duplicates)
    unordered_set<int> varSet;
    for (const auto& clause : cnf) {
        for (int lit : clause) {
            varSet.insert(abs(lit));
        }
    }
    vector<int> variables(varSet.begin(), varSet.end());

    // Initialize assignments to -1 (unassigned)
    unordered_map<int,int> assignments;
    for (int var : variables) {
        assignments[var] = -1;
    }

    stack<Decision> decisionStack;
    int currentDecisionLevel = 0;

    bool sat = cdcl(cnf, assignments, decisionStack, currentDecisionLevel, conflictClause1);
    cout << "\nSAT SOLVER RESULT: ";
    if(sat) {
        cout << "\n\tSATISFIABLE\n\tAssignments:\n";
        for (int var : variables) {
            cout << "\tx" << var << " = " << assignments[var] << "\n";
        }
        
        // Verify the solution
        cout << "\n\tVERIFYING SOLUTION...\n";
        bool allClausesSatisfied = true;
        int clauseNum = 1;
        
        for (const auto& clause : cnf) {
            bool clauseSatisfied = false;
            
            for (int lit : clause) {
                int var = abs(lit);
                int value = assignments[var];
                
                // Check if this literal satisfies the clause
                if ((lit > 0 && value == 1) || (lit < 0 && value == 0)) {
                    clauseSatisfied = true;
                    break;
                }
            }
            
            if (!clauseSatisfied) {
                cout << "\t\tClause " << clauseNum << " is NOT satisfied: ";
                for (int lit : clause) {
                    cout << lit << " ";
                }
                cout << "\n";
                allClausesSatisfied = false;
            }
            clauseNum++;
        }
        
        if (allClausesSatisfied) {
            cout << "\t\t✓ ALL CLAUSES SATISFIED - Solution is CORRECT!\n";
        } else {
            cout << "\t\t✗ VERIFICATION FAILED - Some clauses are not satisfied!\n";
        }
        
    } else {
        cout << "\n\tUNSATISFIABLE\n";
    }

    return 0;
}

// int main() {
//     vector<vector<int>> cnf = {
//     {1, 2, 3},
//     {-1, 2, 3},
//     {1, -2, 3},
//     {1, 2, -3},
//     {-1, -2, 3},
//     {-1, 2, -3},
//     {1, -2, -3},
//     {-1, -2, -3}
// };


//     vector<int> conflictClause1;
//     // Collect all variables (unique, no duplicates)
//     unordered_set<int> varSet;
//     for (const auto& clause : cnf) {
//         for (int lit : clause) {
//             varSet.insert(abs(lit));
//         }
//     }
//     vector<int> variables(varSet.begin(), varSet.end());

//     // Initialize assignments to -1 (unassigned)
//     unordered_map<int,int> assignments;
//     for (int var : variables) {
//         assignments[var] = -1;
//     }

//     stack<Decision> decisionStack;
//     int currentDecisionLevel = 0;

//     bool sat = cdcl(cnf, assignments, decisionStack, currentDecisionLevel, conflictClause1);
//     cout << "\nSAT SOLVER RESULT: ";
//     if(sat) {
//         cout << "\n\tSATISFIABLE\n\tAssignments:\n";
//         for (int var : variables) {
//             cout << "\tx" << var << " = " << assignments[var] << "\n";
//         }
//     } else {
//         cout << "\n\tUNSATISFIABLE\n";
//     }

//     return 0;
// }