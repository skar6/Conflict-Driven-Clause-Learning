#include "cdcl.h"
#include <cmath>   
#include <iostream>
#include <algorithm>

bool decide(unordered_map<int, int>& assignments, stack<Decision>& decisionStack, int& currentDecisionLevel) {
    for (auto& [var, val] : assignments) {
        if(val == -1) {
            assignments[var] = 0;
            decisionStack.push({var, 0, ++currentDecisionLevel, {}});
            cout << "[DECIDE] x" << var << " = 0 at level " << currentDecisionLevel << endl;
            return true;
        }
    }
    return false;
}

bool bcp(const vector<vector<int>>& cnf, 
         unordered_map<int, int>& assignments, 
         stack<Decision>& decisionStack, 
         int& currentDecisionLevel, 
         vector<int>& conflictClause1) 
{
    bool changed = true;

    while (changed) {
        changed = false;

        for (const auto& clause : cnf) {
            int unassignedCount = 0;
            int lastUnassignedLit = 0;
            bool clauseSatisfied = false;

            for (int lit : clause) {
                int var = abs(lit);
                int val = assignments[var];
                if (val == -1) {
                    unassignedCount++;
                    lastUnassignedLit = lit;
                } 
                else if ((val == 1 && lit > 0) || (val == 0 && lit < 0)) {
                    clauseSatisfied = true;
                    break;
                }
            }

            // Conflict: clause unsatisfied and no unassigned literals
            if (!clauseSatisfied && unassignedCount == 0) {
                cout << "[BCP] Conflict detected in clause: ";
                for (int lit : clause) cout << lit << " ";
                cout << endl;
                conflictClause1 = clause;
                return false;
            }

            // Unit propagation
            if (!clauseSatisfied && unassignedCount == 1) {
                int var = abs(lastUnassignedLit);
                int val = (lastUnassignedLit > 0) ? 1 : 0;

                if (assignments[var] == -1) {
                    assignments[var] = val;
                    decisionStack.push({var, val, currentDecisionLevel, clause});
                    cout << "[BCP] Assigning x" << var << " = " << val << " due to unit clause: ";
                    for (int lit : clause) cout << lit << " ";
                    cout << endl;
                    changed = true;
                }
            }
        }
    }

    return true;
}

bool resolveConflict(vector<vector<int>>& cnf,
                     unordered_map<int,int>& assignments,
                     stack<Decision>& decisionStack,
                     int& currentDecisionLevel, 
                     vector<int>& conflictClause1) {

    cout << "[CONFLICT] Starting conflict analysis at level " << currentDecisionLevel << endl;
    
    if (decisionStack.empty() || currentDecisionLevel == 0) {
        cout << "[CONFLICT] UNSAT - cannot backtrack from level " << currentDecisionLevel << endl;
        return false;
    }

    vector<int> learnedClause = conflictClause1;
    bool foundUIP = false;
    
    // Build a map of variable -> decision for faster lookup
    unordered_map<int, Decision> varToDecision;
    stack<Decision> temp = decisionStack;
    while (!temp.empty()) {
        Decision d = temp.top();
        temp.pop();
        varToDecision[d.var] = d;
    }

    // Resolution loop to find First UIP
    while (!foundUIP) {
        int countCurrentLevel = 0;
        int litAtCurrentLevel = 0;
        Decision resolveDecision;

        // Count literals at current decision level
        for (int lit : learnedClause) {
            int var = abs(lit);
            if (varToDecision.find(var) != varToDecision.end()) {
                Decision d = varToDecision[var];
                if (d.decisionLevel == currentDecisionLevel) {
                    countCurrentLevel++;
                    litAtCurrentLevel = lit;
                    resolveDecision = d;
                }
            }
        }

        // Found UIP (exactly one literal from current level)
        if (countCurrentLevel == 1) {
            foundUIP = true;
            cout << "[CONFLICT] Found UIP: x" << abs(litAtCurrentLevel) << endl;
            break;
        }
        
        // If no literals at current level or can't resolve, something is wrong
        if (countCurrentLevel == 0) {
            cout << "[CONFLICT] ERROR: No literals at current level" << endl;
            break;
        }

        // Find a literal to resolve that has antecedents (not a decision)
        bool foundResolvable = false;
        for (int lit : learnedClause) {
            int var = abs(lit);
            if (varToDecision.find(var) != varToDecision.end()) {
                Decision d = varToDecision[var];
                if (d.decisionLevel == currentDecisionLevel && !d.antecedents.empty()) {
                    resolveDecision = d;
                    litAtCurrentLevel = lit;
                    foundResolvable = true;
                    break;
                }
            }
        }
        
        if (!foundResolvable) {
            cout << "[CONFLICT] Cannot find resolvable literal, using first available" << endl;
            break;
        }

        cout << "[CONFLICT] Resolving on x" << abs(litAtCurrentLevel) << endl;
        
        // Remove the literal we're resolving on
        learnedClause.erase(
            remove(learnedClause.begin(), learnedClause.end(), litAtCurrentLevel),
            learnedClause.end()
        );

        // Add literals from antecedent clause (except the resolved literal and its negation)
        for (int lit : resolveDecision.antecedents) {
            int var = abs(lit);
            // Check if literal or its negation already exists
            bool alreadyExists = false;
            for (int existingLit : learnedClause) {
                if (abs(existingLit) == var) {
                    alreadyExists = true;
                    break;
                }
            }
            if (!alreadyExists && var != abs(litAtCurrentLevel)) {
                learnedClause.push_back(lit);
            }
        }
    }

    // Add learned clause to CNF
    cout << "[CONFLICT] Learned clause: ";
    for (int lit : learnedClause) cout << lit << " ";
    cout << endl;
    cnf.push_back(learnedClause);

    // Determine backtrack level (second highest decision level in learned clause)
    int backtrackLevel = 0;
    for (int lit : learnedClause) {
        int var = abs(lit);
        if (varToDecision.find(var) != varToDecision.end()) {
            Decision d = varToDecision[var];
            if (d.decisionLevel < currentDecisionLevel) {
                backtrackLevel = max(backtrackLevel, d.decisionLevel);
            }
        }
    }

    cout << "[CONFLICT] Backtracking from level " << currentDecisionLevel 
         << " to level " << backtrackLevel << endl;

    // Backtrack: undo all assignments above backtrack level
    while (!decisionStack.empty() && decisionStack.top().decisionLevel > backtrackLevel) {
        Decision d = decisionStack.top();
        decisionStack.pop();
        assignments[d.var] = -1;
        cout << "[BACKTRACK] Unassigning x" << d.var << endl;
    }

    currentDecisionLevel = backtrackLevel;

    return true;
}

bool cdcl(vector<vector<int>>& cnf, 
          unordered_map<int, int>& assignments, 
          stack<Decision>& decisionStack, 
          int& currentDecisionLevel, 
          vector<int>& conflictClause1) {
    
    // Initial BCP at decision level 0
    cout << "[CDCL] Starting initial BCP at level 0" << endl;
    if (!bcp(cnf, assignments, decisionStack, currentDecisionLevel, conflictClause1)) {
        cout << "[CDCL] UNSAT - conflict at decision level 0" << endl;
        return false;
    }

    while (true) {
        // Check if all variables are assigned
        if (!decide(assignments, decisionStack, currentDecisionLevel)) {
            cout << "[CDCL] SAT - all variables assigned" << endl;
            return true;
        }

        // BCP after decision - keep trying to resolve conflicts
        bool bcpResult = bcp(cnf, assignments, decisionStack, currentDecisionLevel, conflictClause1);
        
        while (!bcpResult) {
            // Conflict occurred, try to resolve it
            if (!resolveConflict(cnf, assignments, decisionStack, currentDecisionLevel, conflictClause1)) {
                cout << "[CDCL] UNSAT - cannot resolve conflict" << endl;
                return false;
            }
            // After backtracking, run BCP again at the new level
            bcpResult = bcp(cnf, assignments, decisionStack, currentDecisionLevel, conflictClause1);
        }
    }
}

void printDecisionStack(stack<Decision> decisionStack) {
    cout << "=== Decision Stack ===" << endl;
    vector<Decision> decisions;
    while (!decisionStack.empty()) {
        decisions.push_back(decisionStack.top());
        decisionStack.pop();
    }
    // Print in reverse order (bottom to top)
    for (int i = decisions.size() - 1; i >= 0; i--) {
        Decision d = decisions[i];
        cout << "Var: x" << d.var 
             << ", Value: " << d.value 
             << ", Level: " << d.decisionLevel 
             << ", Antecedents: ";
        if (d.antecedents.empty()) {
            cout << "(decision)";
        } else {
            for (int lit : d.antecedents) cout << lit << " ";
        }
        cout << endl;
    }
    cout << "======================" << endl;
}