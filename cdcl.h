#ifndef CDCL_H
#define CDCL_H

#include <vector>
#include <unordered_map>
#include <stack>

using namespace std;

// Decision struct for tracking variable assignments
struct Decision {
    int var;            
    int value;               
    int decisionLevel;
    vector<int> antecedents; // vars that forced this assignment  
};

// Function declarations
bool cdcl(vector<vector<int>>& cnf,
          unordered_map<int,int>& assignments,
          stack<Decision>& decisionStack,
          int& currentDecisionLevel, vector<int>& conflictClause1);

bool decide(unordered_map<int,int>& assignments,
            stack<Decision>& decisionStack,
            int& currentDecisionLevel);

bool bcp(const vector<vector<int>>& cnf,
         unordered_map<int,int>& assignments,
         stack<Decision>& decisionStack,
         int& currentDecisionLevel, vector<int>& conflictClause1);

bool resolveConflict(vector<vector<int>>& cnf, unordered_map<int,int>& assignments,
                     stack<Decision>& decisionStack,
                     int& currentDecisionLevel, vector<int>& conflictClause1);

void printDecisionStack(stack<Decision> decisionStack);

#endif
