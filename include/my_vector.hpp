#ifndef MY_VECTOR_HPP
#define MY_VECTOR_HPP

#include <cmath>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <algorithm>

namespace xdd
{
template <typename T> struct vector {
	int size;
	T *data;
	//因為strcut裡面包含了new 所以一定要自己寫rule of 5
	//否則讓編譯器自己生成會發生double free造成程式崩潰
	int capacity;

	// constructor
	vector(int init_size = 0)
	{
		size = init_size;
		capacity = (init_size > 0) ? init_size : 2;
		data = new T[capacity](); //()的作用是如果T是int或double編譯器會自動填滿0
	}

	vector(int init_size, const T &init_value)
	{
		size = init_size;
		capacity = init_size;
		data = new T[capacity];

		for (int i = 0; i < size; i++) {
			data[i] = init_value;
		}
	}
	// 拷貝建構子 copy constructor
	// 當全新的vector B要長的跟A一樣時(vector B=A;),
	// 執行Deep Copy 避免兩個vector共用同一塊Heap記憶體(Shallow Copy),
	// 防止程式結束時delete一塊記憶體兩次導致crash.
	vector(const vector &other)
	{
		size = other.size;
		capacity = other.capacity;
		data = new T[capacity];
		for (int i = 0; i < size; i++) {
			data[i] = other.data[i];
		}
	}

	// 賦值運算子 copy assignment operator
	// 當兩個已經存在的vector要進行等號賦值時(B=A;)
	// 處理舊的記憶體 並支援連續賦值(A=B=C;)
	vector &operator=(const vector &other)
	{
		// 自我檢查(防止下一步刪掉自己的記憶體)
		if (this == &other) {
			return *this;
		}
		delete[] data;
		size = other.size;
		capacity = other.capacity;
		data = new T[capacity];
		for (int i = 0; i < size; i++) {
			data[i] = other.data[i];
		}
		// 回傳自身的參考 讓他支援連續等號
		return *this;
	}

	/*Move constructor 和 Move Assignment operator
                是專門為了不必要的Deep Copy而生
                以A=B舉例
                當被賦予的值(B)是R-value時就會觸發Move Assignment operator
                如果B是L-value則會使用Copy Assignment operator
                如果是新建的變數vector<T> A = B; 
                會觸發 Copy Constructor；
                而如果是 vector<T> A = std::move(B); 或等號右邊是暫存結果，則會觸發 Move Constructor。*/

	//Move constructor移動建構子
	//在執行swap(vector<T>,vector<T>)的時候為了避免編譯器temp一份新的記憶體然後把東西全部複製過去
	//這個建構子使他只會交換記憶體位置(pointer)而不會造成時間複雜度過高
	//這個建構子適用於 vector<T> temp=std::move(A)
	vector(vector &&other) noexcept
	/*
                * &&other(右參照值):即將被刪除,可以搶走的物件(R-value)
                * noexcept:讓swap不要報錯*/
	{
		//這裡只交換記憶體位置而不是用for迴圈把所有資料值交換
		size = other.size;
		data = other.data;
		capacity = other.capacity;

		other.size = 0;
		other.capacity = 0;
		other.data = nullptr;
		//要把other的記憶體位置設為nullptr
		//不然other執行destructor的時候會把這個記憶體位置的資料清掉
	}

	//Move Assignment operator
	//防止自己賦值給自己
	//適用於 vector<T> A(a,x);
	//      vector<T> B(b,y);
	//此時A,B的大小並不一樣
	//B=std::move(A);
	//B需要先處理好自己的內容才能接收A的內容
	vector &operator=(vector &&other) noexcept
	{
		if (this != &other) {
			delete[] data;
			size = other.size;
			capacity = other.capacity;
			data = other.data;

			other.size = 0;
			other.capacity = 0;
			other.data = nullptr;
		}
		return *this;
	}

	// destructor
	~vector()
	{
		delete[] data;
		data = nullptr;
	}

	// 回傳＆才能真正修改資料值
	T &operator[](int index)
	{
		return data[index];
	}

	const T &operator[](int index) const
	{
		return data[index];
	}

	void push_back(T value)
	{
		if (size == capacity) {
			if (capacity == 0) {
				capacity = 1;
			} else {
				capacity *= 2;
			}
			T *newData = new T[capacity];
			for (int i = 0; i < size; i++) {
				newData[i] = data[i];
			}
			delete[] data;
			data = newData;
		}
		data[size] = value;
		size++;
	}

	void clear()
	{
		size = 0;
	}

	using RealType = std::common_type_t<T, double>;
	// 自動推導最適合的浮點數回傳型別（int/float -> double, long double -> long double）
	RealType len() const
	{
		static_assert(std::is_arithmetic_v<T>, "Vector element type T must be numeric.");

		RealType max_val = 0;
		for (int i = 0; i < this->size; ++i) {
			RealType abs_val = std::abs(static_cast<RealType>(this->data[i]));
			// 先轉型為浮點數再取絕對值，避免最小負整數（如 INT_MIN）直接取絕對值時發生溢位
			if (abs_val > max_val) {
				max_val = abs_val;
			}
		}

		if (max_val == 0 || std::isinf(max_val)) {
			return max_val;
		}

		RealType sum_square = 0;
		for (int i = 0; i < this->size; ++i) {
			RealType temp = static_cast<RealType>(this->data[i]) / max_val;
			sum_square += temp * temp;
		}

		return max_val * std::sqrt(sum_square);
	}

	// ---- 迭代器定義與函式 ----

	// 定義迭代器別名，這讓外部能使用 xdd::vector<T>::iterator
	using iterator = T *;
	using const_iterator = const T *;

	// 1. 非 const 版本：允許透過迭代器修改裡面的值（例如：*v.begin() = 10;）
	iterator begin() noexcept
	{
		return data; // 指向第一個元素 data[0] 的記憶體位置
	}

	iterator end() noexcept
	{
		return data + size; // 指向最後一個元素的下一個位置（Past-the-end）
	}

	// 2. const 版本：當 vector 物件是 const 時（例如 printVector 函式內），必須呼叫此版本
	const_iterator begin() const noexcept
	{
		return data;
	}

	const_iterator end() const noexcept
	{
		return data + size;
	}
};

template <typename T> using matrix = vector<vector<T> >;

//matrix*matrix
template <typename T> matrix<T> matrixMulti(const matrix<T> &A, const matrix<T> &B)
{
	int colA;
	if (A.size == 0) {
		colA = 0;
	} else {
		colA = A[0].size;
	}

	int rowB = B.size;
	if (colA == 0 || rowB == 0 || colA != rowB) {
		std::cout << "Column A=" << colA << ", row B=" << rowB << std::endl;
		throw std::invalid_argument("matMul: Matrix dimensions do not match.");
	}
	int rowA = A.size;
	int colB = B[0].size;
	matrix<T> result(rowA, vector<T>(colB, T()));
	for (int i = 0; i < rowA; i++) {
		for (int k = 0; k < colA; k++) {
			T r = A[i][k];
			for (int j = 0; j < colB; j++) {
				result[i][j] += r * B[k][j];
			}
		}
	}
	return result;
}
//matrix*vector=vector
template <typename T> vector<T> matrixMulti(const matrix<T> &M, const vector<T> &V)
{
	int colM = M[0].size;
	int lenV = V.size;
	if (colM == 0 || lenV == 0 || colM != lenV) {
		std::cout << "Column M=" << colM << ", len V=" << lenV << std::endl;
		throw std::invalid_argument("matMul: Matrix dimensions do not match.");
	}
	int rowM = M.size;
	vector<T> result(rowM, NAN);
	for (int i = 0; i < rowM; i++) {
		T temp = T();
		for (int j = 0; j < colM; j++) {
			temp += M[i][j] * V[j];
		}
		result[i] = temp;
	}
	return result;
}
//vector*matrix=vector
template <typename T> vector<T> matrixMulti(const vector<T> &V, const matrix<T> &M)
{
	int rowM = M.size;
	int colM = (rowM > 0) ? M[0].size : 0;
	int lenV = V.size;

	if (rowM == 0 || colM == 0 || lenV == 0 || lenV != rowM) {
		std::cout << "len V=" << lenV << ", Row M=" << rowM << std::endl;
		throw std::invalid_argument("matMul: Vector*Matrix dimensions do not match.");
	}

	vector<T> result(colM, T());

	for (int i = 0; i < rowM; i++) {
		T v_i = V[i];
		for (int j = 0; j < colM; j++) {
			result[j] += v_i * M[i][j];
		}
	}
	return result;
}

template <typename T> void transformInPlace(matrix<T> &M)
{
	if (M.size == 0 || M.size != M[0].size) {
		throw std::invalid_argument("In-place transpose requires a square matrix.");
	}
	for (int i = 0; i < M.size; i++) {
		for (int j = i + 1; j < M.size; j++) {
			std::swap(M[i][j], M[j][i]);
		}
	}
}

template <typename T> matrix<T> transpose(const matrix<T> &M)
{
	if (M.size == 0)
		return matrix<T>(0);

	int row = M.size;
	int col = M[0].size;
	// 轉置後的維度變成 col * row
	matrix<T> res(col, vector<T>(row));

	for (int i = 0; i < row; i++) {
		for (int j = 0; j < col; j++) {
			res[j][i] = M[i][j];
		}
	}
	return res;
}

template <typename T> void printVector(const vector<T> &V)
{
	int digits = 4;
	digits *= -1;
	double precision = pow(10, digits);
	int len = V.size;
	for (int i = 0; i < len; i++) {
		if (std::fabs(V[i]) < precision) {
			std::cout << std::setw(10) << 0;
		} else {
			std::cout << std::setw(10) << std::fixed << std::setprecision(digits * (-1))
				  << V[i];
		}
	}
}

template <typename T> void printMatrix(const matrix<T> &M)
{
	int row = M.size;
	for (int i = 0; i < row; i++) {
		printVector(M[i]);
		std::cout << std::endl;
	}
}

template <typename T> void fillVector(vector<T> &V)
{
	// 檢查 cin 的緩衝區裡面有沒有殘留換行符號，有的話才清除
	if (std::cin.peek() == '\n') {
		std::cin.ignore();
	}
	//int length = V.size;
	// cout<<"Put all value in same line and divide them by <space>."<<endl;
	std::string line;

	std::getline(std::cin, line);
	std::stringstream ssline(line);
	T num;
	V.clear();
	while (ssline >> num) {
		V.push_back(num);
	}
	line = "";
}

template <typename T> void fillMatrix(matrix<T> &M)
{
	int row = M.size;
	std::cout << "Put the element here(by row):\n";
	std::cout << "Put all value in the same row in same line and divide them by "
		     "<space> and press <Enter> after finished a row."
		  << std::endl;
	for (int i = 0; i < row; i++) {
		fillVector(M[i]);
	}
}

template <typename T> matrix<T> readMatrixFromIstream()
{
	int row, col;
	std::cout << "The size of matrix A.(row,column)" << std::endl;
	std::cin >> row >> col;

	matrix<double> M(row, vector<double>(col, 0));
	std::cout << "Put in the value of the matrix A." << std::endl;
	fillMatrix(M);
	return M;
}

template <typename T> void removeByValue(vector<T> &V, const vector<T> &blacklist)
{
	auto new_end = std::remove_if(V.begin(), V.end(), [&blacklist](const T &x) {
		return std::find(blacklist.begin(), blacklist.end(), x) != blacklist.end();
	});
	V.size = new_end - V.begin();
}

template <typename T> void removeByIndex(vector<T> &V, const vector<int> &indexList)
{
	int writePos = 0; //要被覆蓋掉的值的指標(最後會是size)
	for (int readPos = 0; readPos < V.size; readPos++) {
		bool isInBlackList =
			(std::find(indexList.begin(), indexList.end(), readPos) != indexList.end());
		//現在這個index有沒有在blacklist裡面
		if (!isInBlackList) {
			V.data[writePos] = V.data[readPos];
			writePos++;
		}
		//如果他不在blacklist裡面就把他寫回去V裡面
	}
	V.size = writePos;
}

// P[i] = j 代表目前在 b[i] 的數值，原本應該在 x[j] 的位置
template <typename T> void resortVector(vector<T> &V, xdd::vector<int> P)
{
	int row = V.size;

	for (int i = 0; i < row; i++) {
		while (i != P[i]) {
			std::swap(V[i], V[P[i]]);
			std::swap(P[i], P[P[i]]);
		}
	}
}

}

#endif
