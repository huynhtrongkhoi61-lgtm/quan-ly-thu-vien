#ifndef LOANMANAGER_H
#define LOANMANAGER_H

#include "DataStructures.h"

bool borrowBook(LoanManager& lm, BookHashTable& catalog, const LoanRecord& newLoan);
bool returnBook(LoanManager& lm, BookHashTable& catalog, const string& loanId);
vector<LoanRecord> getMostOverdueLoans(LoanManager& lm, int currentDate, int k);
int calculateFine(int dueDate, int checkDate, int finePerDay = 5000);
bool loadLoansCSV(LoanManager& lm, const string& filePath);
bool saveLoansCSV(const LoanManager& lm, const string& filePath);

#endif 
 
