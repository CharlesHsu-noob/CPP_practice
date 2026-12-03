#ifndef MATRIX_ANALYZE_HPP
#define MATRIX_ANALYZE_HPP

#include "my_vector.hpp"

namespace xdd
{
// Column Row decompose
vector<int> GE(matrix<double> &A);
vector<int> backGE(matrix<double> &A, vector<int> &freeCol);
void rref(matrix<double> &A);
matrix<double> getC(matrix<double> &A, vector<int> &pivotCol);
std::pair<matrix<double>, matrix<double> > CR_decompose(matrix<double> &A);

// Find nullspace
vector<int> getPivotCol(const matrix<double> &M);
vector<int> colChange(matrix<double> &M, vector<int> pivotCol);
vector<vector<double> > nullspace(matrix<double> &A);

// Inverse
void LbackSub(const matrix<double> &A, const vector<double> &b, vector<double> &value);
void UbackSub(const matrix<double> &A, const vector<double> &b, vector<double> &value);
void LUdecompose(matrix<double> &A, vector<int> &P_idx);
void solInverseVector(const matrix<double> &LU, const vector<int> &P_idx, matrix<double> &Ainv);
matrix<double> inverse(matrix<double> A_copy);

// Solve linear system
int isLinearSysSolvable(const matrix<double> &M, const vector<double> &v);
void extendedMatrixGE(matrix<double> &A, vector<int> &P, vector<double> &b);
vector<double> backSub(const matrix<double> &A, const vector<double> &b);
void debugInfo(const matrix<double> &A, const vector<int> &P, const vector<double> &b);
vector<double> solLinearSys(matrix<double> &A, vector<double> &b);

// QR decompose
std::pair<matrix<double>, matrix<double> > getMuAndR(const matrix<double> &M);
matrix<double> getH(const vector<double> &mu);
matrix<double> getQ(const vector<vector<double> > &mu);
vector<double> calculateQTxb(const vector<vector<double> > &mu, const vector<double> &v);
vector<double> getLeastSqrtSol(const std::pair<matrix<double>, matrix<double> > &MuAndR,
			       const vector<double> &v);
}

#ifndef MATRIX_ANALYZE_CPP
#include "matrix_analyze.cpp"
#endif

#endif
