#ifndef MATRIX_ANALYZE_CPP
#define MATRIX_ANALYZE_CPP

#ifndef MATRIX_ANALYZE_HPP
#include "matrix_analyze.hpp"
#endif

#include <utility>
#include <cmath>
#include <algorithm>
#include <limits>
#include <stdexcept>

namespace xdd
{
//Column Row decompose
//return free column's posision
vector<int> GE(matrix<double> &A)
{
	double tolerance = 1e-9;
	/*CR分解不需要row change*/
	int row, col;
	row = A.size;
	col = A[0].size;
	vector<int> freeCol;
	int freeColCount = 0;

	for (int i = 0; i < col; i++) {
		//每一個col都從 [當前row-已經有的free col數] 開始找
		int currentRow = i - freeColCount;
		if (currentRow > row || currentRow == row) {
			freeCol.push_back(
				i); // 已經沒有 row 可以提供 pivot 了，剩下的 column 必定是 free column
			freeColCount++;
			continue;
		}
		double pivot = A[currentRow][i];
		int count = currentRow;
		while (std::fabs(pivot) < tolerance && (count + 1) < row) {
			A[count][i] = 0;
			count++;
			pivot = A[count][i];
		}

		if (std::fabs(pivot) < tolerance) {
			A[count][i] = 0;
			freeCol.push_back(i);
			freeColCount++;
			continue;
		} // 如果這個col全部都是0那就直接換下一個col作消去

		if (count != currentRow) { // 代表要作row change
			std::swap(A[currentRow], A[count]);
			//CR分解最後的rref會是上三角矩陣所以row change不需要記錄下來
		}

		for (int j = currentRow + 1; j < row; j++) {
			double elim = A[j][i];
			if (std::fabs(elim) < tolerance) {
				A[j][i] = 0.0;
				continue;
			}
			double multiplier = elim / pivot;
			for (int k = i + 1; k < col; k++) {
				// 當pivot那一row對應col的元素*倍率
				double coff = A[currentRow][k] * multiplier;
				A[j][k] = A[j][k] - coff;
			}
			A[j][i] = 0.0;
		}
	}
	return freeCol;
}
//return pivot column
vector<int> backGE(matrix<double> &A, vector<int> &freeCol)
{
	double tol = 1e-9;
	/*CR分解不需要row change*/
	int row, col;
	row = A.size;
	col = A[0].size;

	vector<int> pivotCol(col, 0);
	for (int i = 0; i < col; i++) {
		pivotCol[i] = i;
	}
	//只需要對pivot col作消去 free column不用管他
	removeByValue(pivotCol, freeCol);
	int GE_level = pivotCol.size;

	int currentRow = row - 1;
	for (int i = GE_level - 1; i > (-1); i--) {
		int currentCol = pivotCol[i];
		double pivot = A[currentRow][currentCol];
		int count = currentRow;
		while (std::fabs(pivot) < tol && (count - 1) > (-1)) {
			A[count][currentCol] = 0;
			count--;
			pivot = A[count][currentCol];
		}
		currentRow = count;

		for (int j = currentRow - 1; j > (-1); j--) {
			double elim = A[j][currentCol];
			if (std::fabs(elim) < tol) {
				A[j][currentCol] = 0.0;
				continue;
			}
			double multiplier = elim / pivot;
			for (int k = currentCol + 1; k < col; k++) {
				// 當pivot那一row對應col的元素*倍率
				double coff = A[currentRow][k] * multiplier;
				A[j][k] = A[j][k] - coff;
			}
			A[j][currentCol] = 0.0; //手動賦值
		}
		currentRow--;
	}
	return pivotCol;
}

//return C ,R use A's memory space
void rref(matrix<double> &A)
{
	double tolerance = 1e-9;
	int row = A.size;
	int col = A[0].size;
	bool isZeroRow = true;
	vector<int> zeroRow;
	for (int i = 0; i < row; i++) {
		isZeroRow = true;
		for (int j = 0; j < col; j++) {
			if (std::fabs(A[i][j]) > tolerance) {
				isZeroRow = false;
				double pivot = A[i][j];
				A[i][j] = 1.0;
				for (int k = j + 1; k < col; k++) {
					if (std::fabs(A[i][k]) < tolerance) {
						A[i][k] = 0;
					} else {
						A[i][k] /= pivot;
					}
				}
				break;
			} else {
				A[i][j] = 0;
			}
		}
		if (isZeroRow) {
			zeroRow.push_back(i);
		}
	}
	removeByIndex(A, zeroRow);
}

matrix<double> getC(matrix<double> &A, vector<int> &pivotCol)
{
	int row = A.size;
	int col = pivotCol.size;
	matrix<double> C(row, vector<double>(col, 0));
	for (int i = 0; i < col; i++) {
		for (int j = 0; j < row; j++) {
			C[j][i] = A[j][pivotCol[i]];
		}
	}
	return C;
}

std::pair<matrix<double>, matrix<double> > CR_decompose(matrix<double> &A)
{
	matrix<double> Acopy = A;
	vector<int> freeCol, pivotCol;
	freeCol = GE(Acopy);

	pivotCol = backGE(Acopy, freeCol);

	rref(Acopy);

	matrix<double> C = getC(A, pivotCol);

	return std::pair<matrix<double>, matrix<double> >(C, Acopy);
}

//find nullspace

vector<int> getPivotCol(const matrix<double> &M)
{
	double tolerance = 1e-9;
	//require M is in R_0 type
	int row = M.size;
	int col = M[0].size;
	vector<int> pivotCol;

	for (int i = 0; i < row; i++) {
		for (int j = i; j < col; j++) {
			if (std::fabs(M[i][j]) > tolerance) {
				pivotCol.push_back(j);
				break;
			}
		}
	}
	return pivotCol;
}

//return permutation of col change in vector type
//P[i]=j means that in M which M be column changed,
//original M's j-th column be change to i-th col in M_colChange.
vector<int> colChange(matrix<double> &M, vector<int> pivotCol)
{
	//change free columns to the right

	vector<int> P(M[0].size);
	for (int i = 0; i < M[0].size; i++) {
		P[i] = i;
	}

	for (int i = 0; i < pivotCol.size; i++) {
		if (pivotCol[i] != i) {
			for (int j = 0; j < M.size; j++) {
				std::swap(M[j][i], M[j][pivotCol[i]]);
			}
			std::swap(P[pivotCol[i]], P[i]);
		}
	}
	return P;
}
vector<vector<double> > nullspace(matrix<double> &A)
{
	matrix<double> R = CR_decompose(A).second;

	//處理零矩陣
	if (R.size == 0) {
		int col = A[0].size;
		vector<vector<double> > basis(col, vector<double>(col, 0));
		for (int i = 0; i < col; i++) {
			basis[i][i] = 1.0;
		}
		return basis;
	}

	//C因為不會用到所以可以直接不接收
	vector<int> pivotCol = getPivotCol(R);

	if (R[0].size == pivotCol.size) {
		return vector<vector<double> >(0);
	}
	vector<int> P = colChange(R, pivotCol);

	matrix<double> x_n(R[0].size - pivotCol.size, vector<double>(R[0].size, 0));

	for (int i = 0; i < x_n.size; i++) {
		for (int j = 0; j < pivotCol.size; j++) {
			x_n[i][j] = -R[j][pivotCol.size + i]; // 直接取負號，免去 backSub
		}
		x_n[i][pivotCol.size + i] = 1.0;
	}

	//resort x_n
	for (int i = 0; i < x_n.size; i++) {
		//總共有i個row要檢查 i代表row index
		resortVector(x_n[i], P);
	}

	return x_n;
}

//inverse
void LbackSub(const matrix<double> &A, const vector<double> &b, vector<double> &value)
{ // Back substitution
	// LU version
	//A同時包含L和U
	int row = b.size;
	int col = A[0].size;
	double temp_b;
	for (int i = 0; i < row; i++) { // 由上往下
		temp_b = b[i];
		for (int j = 0; j < i; j++) {
			temp_b -= A[i][j] * value[j];
		}
		//L的對角線是1所以不需要除
		value[i] = temp_b;
	}
}

void UbackSub(const matrix<double> &A, const vector<double> &b, vector<double> &value)
{ // Back substitution
	// LU version
	//A同時包含L和U
	int row = b.size;
	int col = A[0].size;
	double temp_b;
	for (int i = row - 1; i > (-1); i--) {
		temp_b = b[i];
		for (int j = i + 1; j < col; j++) {
			temp_b -= A[i][j] * value[j];
		}
		temp_b /= A[i][i];
		value[i] = temp_b;
	}
}

void LUdecompose(matrix<double> &A, vector<int> &P_idx)
{
	double tol = 1e-9;
	int row = A.size;
	int col = A[0].size;
	int GE_level;
	if (row < col) {
		GE_level = row;
	} else {
		GE_level = col;
	}
	for (int i = 0; i < GE_level; i++) {
		/*
         *這個矩陣消去完後就會變成U
         *而U是一個上三角矩陣,所有下半部元素都是0(包含對角線),
         *所以可以直接把下半部拿來儲存L,因為L是下三角矩陣(對角線上的數字都為1所以也不需要額外存)
         *所以最後A會變成一個合體矩陣
         * */
		double pivot = A[i][i];
		int count = i;
		while (std::fabs(pivot) <= tol && (count + 1) < row) {
			count++;
			pivot = A[count][i];
		}
		if (std::fabs(pivot) <= tol) {
			continue;
		}
		if (count != i) {
			std::swap(A[i], A[count]);
			std::swap(P_idx[i], P_idx[count]);
		}
		for (int j = i + 1; j < row; j++) {
			double elim = A[j][i];
			double multiplier = elim / pivot;
			if (elim == 0) {
				continue;
			}
			for (int k = i + 1; k < col; k++) {
				// 當pivot那一行對應col的元素*倍率
				A[j][k] -= A[i][k] * multiplier;
			}
			A[j][i] = multiplier;
		}
	}
}

void solInverseVector(const matrix<double> &LU, const vector<int> &P_idx, matrix<double> &Ainv)
{
	//此時A上半部是U,下半部是L
	//接下來要求U^-1,L^-1
	//Let PAx=LUx=Pe,[x1,x2,x3...]=A^-1 ; [e1,e2,e3...]=I.
	//let Ux=y, then Ly=Pe.=>Pe_i=P[i]
	int row = LU.size;
	int col = LU[0].size;
	vector<double> y(row, 0.0);
	vector<double> x(row, 0.0);
	vector<double> e(row, 0.0);
	for (int i = 0; i < col; i++) {
		//重置e
		for (int j = 0; j < row; j++) {
			e[j] = 0;
		}
		//找出1應該要放在e的哪一個位置
		for (int j = 0; j < row; j++) {
			if (P_idx[j] == i) {
				e[j] = 1.0;
				break;
			}
		}

		LbackSub(LU, e, y);
		UbackSub(LU, y, x);
		for (int j = 0; j < row; j++) {
			Ainv[j][i] = x[j];
		}
	}
}

matrix<double> inverse(matrix<double> A_copy)
{
	int row = A_copy.size;
	matrix<double> Ainv = matrix<double>(row, vector<double>(row, NAN));

	vector<int> P_idx(row);
	for (int i = 0; i < row; i++) {
		P_idx[i] = i;
	}

	LUdecompose(A_copy, P_idx);

	solInverseVector(A_copy, P_idx, Ainv);

	return Ainv;
}

//solve linear system
int isLinearSysSolvable(const matrix<double> &M, const vector<double> &v)
{
	double tol = 1e-9;
	int row = M.size;
	int col = M[0].size;

	for (int i = row - 1; i >= 0; i--) {
		bool isZeroRow = true;

		for (int j = i; j < col; j++) {
			if (std::fabs(M[i][j]) > tol) {
				isZeroRow = false;
				break;
			}
		}

		if (isZeroRow) {
			if (std::fabs(v[i]) > tol) {
				return -1; // no solution
			}
			return 0; // infinite solutions
		}
	}

	return 1; // unique solution
}

void extendedMatrixGE(matrix<double> &A, vector<int> &P, vector<double> &b)
{
	int row, col;
	row = A.size;
	col = A[0].size;
	int GE_level;
	if (row < col) {
		GE_level = row;
	} else {
		GE_level = col;
	}
	for (int i = 0; i < GE_level; i++) {
		double pivot = A[i][i];
		int count = i;
		while (std::fabs(pivot) < 1e-9 && (count + 1) < row) {
			A[count][i] = 0; //has a vaey small pivot be 0
			count++;
			pivot = A[count][i];
		}

		if (std::fabs(pivot) < 1e-9) {
			A[count][i] = 0;
			continue;
		}

		if (count != i) { // 代表要作row change
			std::swap(A[i], A[count]);
			std::swap(P[i], P[count]);
			std::swap(b[i], b[count]);
		}

		for (int j = i + 1; j < row; j++) {
			double elim = A[j][i];
			if (std::fabs(elim) < 1e-9) {
				A[j][i] = 0.0;
				continue;
			}
			double multiplier = elim / pivot;

			for (int k = i + 1; k < col; k++) {
				double coff =
					A[i][k] * multiplier; // 當pivot那一row對應col的元素*倍率
				A[j][k] = A[j][k] - coff;
			}
			A[j][i] = 0.0; //手動賦值

			b[j] -= b[i] * multiplier;
		}
	}
}

vector<double> backSub(const matrix<double> &A, const vector<double> &b)
{ // Back substitution
	int row = b.size;
	int col = A[0].size;
	double temp_b;
	vector<double> value(row, NAN);
	for (int i = row - 1; i > (-1); i--) {
		temp_b = b[i];
		for (int j = i + 1; j < col; j++) {
			temp_b -= A[i][j] * value[j];
		}
		temp_b /= A[i][i];
		value[i] = temp_b;
	}
	return value;
}

void debugInfo(const matrix<double> &A, const vector<int> &P, const vector<double> &b)
{
	std::cout << "A after GE:" << std::endl;
	printMatrix(A);
	std::cout << "P:" << std::endl;
	printVector(P);
	std::cout << "b after GE:" << std::endl;
	printVector(b);
}

vector<double> solLinearSys(matrix<double> &A, vector<double> &b)
{
	int row = A.size;

	vector<int> P(row);
	for (int i = 0; i < row; i++) {
		P[i] = i;
	}

	extendedMatrixGE(A, P, b);

	if (isLinearSysSolvable(A, b) != 1) {
		std::cout << "This matrix is not solvable or has infinite solution!" << std::endl;
		std::cout << "R_0 of A:" << std::endl;
		printMatrix(A);
		std::cout << "b:" << std::endl;
		printVector(b);
		return vector<double>(row, NAN);
	}

	vector<double> x = backSub(A, b);

	return x;
}

//QR decompose

std::pair<matrix<double>, matrix<double> > getMuAndR(const matrix<double> &M)
{
	//Because R is an upper triangular matrix,
	//we can use its lower part to store mu vector.
	int row = M.size;
	int col = M[0].size;
	if (row < col) {
		throw std::invalid_argument("Number of rows must be >= number of columns.");
	}
	int steps = std::min(row, col);
	vector<vector<double> > mu(steps);
	vector<vector<double> > R = M;

	for (int i = 0; i < steps; i++) {
		int v_size = row - i;
		vector<double> v(v_size);
		for (int j = 0; j < v_size; j++) {
			v[j] = R[i + j][i];
		}
		double len = v.len();
		if (len == 0) {
			mu[i] = vector<double>(v_size, 0.0);
			continue;
		}
		int sign = (v[0] >= 0) ? 1 : -1;
		v[0] += sign * len;
		double v_len = v.len();
		vector<double> mu_i;
		for (int j = 0; j < v.size; j++) {
			mu_i.push_back(v[j] / v_len);
		}
		mu[i] = mu_i;

		//calulate 2/v^Tv
		double beta = 2 / (v_len * v_len);

		//H=I-beta*vv^T update R right down submatrix [i...row-1][i...col-1]
		for (int c = i; c < col; c++) {
			double dot = 0.0;
			for (int r = 0; r < v_size; r++) {
				dot += v[r] * R[i + r][c];
			}

			for (int r = 0; r < v_size; r++) {
				R[i + r][c] -= beta * dot * v[r];
			}
		}
		//force R be upper triangular matrix;
		for (int r = i + 1; r < row; r++) {
			R[r][i] = 0.0;
		}
	}

	return std::make_pair(std::move(mu), std::move(R));
}

matrix<double> getH(const vector<double> &mu)
{
	//H=I-2mu*mu^T
	int size = mu.size;
	matrix<double> H(size, vector<double>(size, 0.0));
	for (int i = 0; i < size; i++) { //row index
		for (int j = 0; j < size; j++) { //col index
			if (i == j) {
				H[i][j] = 1 - 2 * mu[i] * mu[j];
			} else {
				H[i][j] = (-2) * mu[i] * mu[j];
			}
		}
	}
	return H;
}

matrix<double> getQ(const vector<vector<double> > &mu)
{
	int steps = mu.size;
	int row = mu[0].size;
	matrix<double> Q(row, vector<double>(row, 0.0));
	for (int i = 0; i < row; i++) { //initalize Q as identity
		Q[i][i] = 1;
	}
	for (int i = 0; i < steps; i++) {
		int v_size = mu[i].size;
		int offset = row - v_size;
		//QH=Q-2(Qu)u^T
		vector<double> Qu(row, 0.0);
		//2Qu=vector
		for (int j = 0; j < row; j++) {
			for (int k = 0; k < v_size; k++) {
				Qu[j] += Q[j][offset + k] * mu[i][k];
			}
			Qu[j] *= 2;
		}
		for (int j = 0; j < row; j++) {
			for (int k = 0; k < v_size; k++) {
				Q[j][offset + k] -= Qu[j] * mu[i][k];
			}
		}
	}
	return Q;
}

vector<double> calculateQTxb(const vector<vector<double> > &mu, const vector<double> &v)
{
	//calculate Q^T*b
	//Q=H(1)*H(2)*...*H(n-1)*H(n)
	//Q^T=H(n)^T*H(n-1)^T*...*H(2)^T*H(1)^T
	//H is reflection matrix, it is symmetric, H^T=H.
	//Q^T=H(n)H(n-1)...H(2)H(1)
	//H*b=(I-u*u^T)b=b-2u(u^tb)->number
	//   =b-2cu, c is a number
	int steps = mu.size;
	int dim = v.size;
	vector<double> projV = v;
	for (int i = 0; i < steps; i++) {
		//calculate mu^T*b (inner product)
		int v_size = mu[i].size;
		int offset = dim - v_size; // dim-v_size=i
		double innerProduct = 0.0;

		for (int j = 0; j < v_size; j++) {
			innerProduct += mu[i][j] * projV[offset + j];
		}
		if (innerProduct == 0) {
			continue;
		}

		//calculate b-2u*(inner product)
		double c = 2 * innerProduct;
		for (int j = 0; j < v_size; j++) {
			projV[offset + j] -= c * mu[i][j];
		}
	}
	return projV;
}

vector<double> getLeastSqrtSol(const std::pair<matrix<double>, matrix<double> > &MuAndR,
			       const vector<double> &v)
{
	// Requires:
	// 1. M.rows >= M.cols
	// 2. M has full column rank
	// 3. v.size == M.rows
	const auto &[mu, R] = MuAndR;
	//calulate R*x=Q^T*b
	vector<double> QTb = calculateQTxb(mu, v);
	//solve Rx=V, R is an upper triangular matrix, only need back sub
	// Back substitution
	int col = R[0].size;
	vector<double> x(col);
	double temp_b;

	//calulate tol
	double maxDiag = 0.0;

	for (int i = 0; i < col; i++) {
		maxDiag = std::max(maxDiag, std::fabs(R[i][i]));
	}

	double tol = std::numeric_limits<double>::epsilon() * std::max(R.size, col) * maxDiag;

	for (int i = col - 1; i > (-1); i--) { // 由下往上
		//先假設M,R full rank
		// Relative pivot tolerance:
		// tol = epsilon * max(m, n) * max(|R[i][i]|)
		// where max(|R[i][i]|) is the largest absolute diagonal element of R.
		//
		// tol = ε * max(m, n) * max_i |R(i,i)|
		if (std::fabs(R[i][i]) <= tol) {
			throw std::runtime_error("Matrix is numerically rank deficient.");
		}
		temp_b = QTb[i];
		for (int j = i + 1; j < col; j++) {
			temp_b -= R[i][j] * x[j];
		}
		temp_b /= R[i][i];
		x[i] = temp_b;
	}
	return x;
}
}

#endif
