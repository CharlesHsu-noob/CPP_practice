#include <iostream>
#include <iomanip>
#include <cmath>
#include <vector>

using namespace std;

const long long int BASE = 1000000000;

int main()
{
	int n;
	while (cin >> n) {
		vector<long long int> num(1, 0); //every element store 1e9
		num[0] = 1;
		int carry = 0;
		for (int i = 1; i <= n; i++) {
			carry = 0;
			for (int j = 0; j < num.size(); j++) {
				num[j] *= i;
				num[j] += carry;
				carry = num[j] / BASE;
				num[j] = num[j] % BASE;
			}
			if (carry > 0) {
				num.push_back(carry);
			}
		}
		/*
	cout << num.back();
	for (int i = (int)num.size() - 2; i >= 0; i--) {
		cout << setw(9) << setfill('0') << num[i];
	}
	cout << endl;*/

		int ans = 0;
		for (int i = 0; i < num.size(); i++) {
			long long int temp = num[i];
			if (temp == 0) {
				continue;
			}
			while (temp > 0) {
				ans += temp % 10;
				temp /= 10;
			}
		}

		cout << ans << endl;
	}
	return 0;
}