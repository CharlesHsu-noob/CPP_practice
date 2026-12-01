#include <iostream>
//#include <tuple>
#include <utility>
#include <limits>
#include <algorithm>

#include "my_vector.hpp"

using namespace std;
using xdd::vector;
using xdd::matrix;

//include from sol_linear_sys.cpp
//vector<double> backSub(const matrix<double> &A, const vector<double> &b);
//end include

pair<matrix<double>, matrix<double> > getMuAndR(const matrix<double> &M)
{
	//Because R is an upper triangular matrix,
	//we can use its downer part to store mu vector.
	int row = M.size;
	int col = M[0].size;
	if (row < col) {
		throw std::invalid_argument("Number of rows must be >= number of columns.");
	}
	int steps = min(row, col);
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
	//H=I-mu*mu^T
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
		/*
		matrix<double> H = getH(mu[i]);
		// H 只會影響 Q 的第 offset 到 row-1 個 column，但會影響 Q 的每一個 row (0 到 row-1)
		// [A  B]*[I  0]=[A  BH]
		// [C  D] [0  H] [C  DH]
		for (int r_idx = 0; r_idx < row; r_idx++) { //row index
			//避免覆蓋掉原本Q的值
			vector<double> temp_row(v_size, 0.0);

			//Q[r_idx][offset ... row-1] * H (用 k,c_idx 順序維持 H 連續讀取)
			for (int k = 0; k < v_size; k++) {
				double q_val = Q[r_idx][k + offset];
				if (q_val == 0) {
					continue;
				}
				for (int c_idx = 0; c_idx < v_size; c_idx++) {
					temp_row[c_idx] += q_val * H[k][c_idx];
				}
			}
			//寫回Q
			for (int m = 0; m < v_size; m++) {
				Q[r_idx][offset + m] = temp_row[m];
			}
		}
                */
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

vector<double> getLeastSqrtSol(const pair<matrix<double>, matrix<double> > &MuAndR,
			       const vector<double> &v)
{
	// Requires:
	// 1. M.rows > M.cols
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
		for (int j = i + 1; j < col; j++) { //起點是第i row第i+1 col
			temp_b -= R[i][j] * x[j];
		}
		temp_b /= R[i][i];
		x[i] = temp_b;
	}
	return x;
}

int main()
{
	cout << "----QR decompose----" << endl;
	int mode = -1;
	cout << "Choose a mode:" << endl;
	cout << "1.Do QR decompose"
		"(output Q and R, full rank version, may contain nullspace basis)\n"
		"2.Project a vector on a matrix\n"
	     << endl;
	cin >> mode;
	switch (mode) {
	case (1): {
		matrix<double> M = xdd::readMatrixFromIstream<double>();
		matrix<double> Q;
		auto [mu, R] = getMuAndR(M);
		Q = getQ(mu);
		cout << "Q= " << endl;
		xdd::printMatrix(Q);
		cout << "\n R= " << endl;
		xdd::printMatrix(R);
		cout << endl;
		break;
	}
	case (2): {
		matrix<double> M = xdd::readMatrixFromIstream<double>();
		cout << "vector:" << endl;
		vector<double> v;
		xdd::fillVector(v);

		vector<double> x = getLeastSqrtSol(getMuAndR(M), v);

		//projection vector p=Ax
		vector<double> p = xdd::matrixMulti(M, x);

		//error e=b-p
		vector<double> e(M.size);
		for (int i = 0; i < M.size; i++) {
			e[i] = v[i] - p[i];
		}

		cout << "the least squares solution x is:" << endl;
		xdd::printVector(x);
		cout << endl;
		cout << "the projection p on M is:" << endl;
		xdd::printVector(p);
		cout << endl;
		cout << "the error e=b-p:" << endl;
		xdd::printVector(e);
		cout << endl;
		break;
	}
	default: {
		break;
	}
	}

	/*
	cout << "verify Q*R=M:" << endl;
	xdd::printMatrix(xdd::matrixMulti(Q, R));
	cout << endl;*/
	return 0;
}
