#include <iostream>
#include <tuple>

#include "my_vector.hpp"

using namespace std;
using xdd::vector;
using xdd::matrix;

tuple<matrix<double>, matrix<double> > getMuAndR(const matrix<double> &M)
{
	//Because R is an upper triangular matrix,
	//we can use its downer part to store mu vector.
	int row = M.size;
	int col = M[0].size;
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

	return std::make_tuple(mu, R);
}

matrix<double> getH(vector<double> mu)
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
	}
	return Q;
}

int main()
{
	cout << "----QR decompose----" << endl;
	int mode = -1;
	cout << "Choose a mode:" << endl;
	cout << "1.Do QR decompose(output Q and R)\n"
		"2.Project a vector on a matrix\n"
	     << endl;
	cin >> mode;
	switch (mode) {
	case (1): {
		matrix<double> M = xdd::readMatrixFromIstream<double>();
		matrix<double> Q, R, mu;
		tie(mu, R) = getMuAndR(M);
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
