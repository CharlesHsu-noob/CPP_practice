#include <iostream>
#include <string>
#include <iomanip>

using namespace std;

bool isPalindrome(int n)
{
	int rev = 0;
	int origianl = n;
	while (n > 0) {
		rev = 10 * rev + n % 10;
		n /= 10;
	}
	return origianl == rev;
}

int main()
{
	int n;
	cin >> n;
	int time[n][2];

	for (int i = 0; i < n; i++) {
		string temp = "";
		cin >> temp;
		time[i][0] = 10 * (int)(temp[0] - '0') + (int)(temp[1] - '0');
		time[i][1] = 10 * (int)(temp[3] - '0') + (int)(temp[4] - '0');
	}

	int ans[n][2];
	for (int i = 0; i < n; i++) {
		while (true) {
			time[i][1]++; //M++
			if (time[i][1] == 60) {
				time[i][1] = 0;
				time[i][0] = (time[i][0] + 1) % 24;
			}
			if (isPalindrome(100 * time[i][0] + time[i][1])) {
				ans[i][0] = time[i][0];
				ans[i][1] = time[i][1];
				break;
			}
		}
	}

	for (int i = 0; i < n; i++) {
		cout << setw(2) << setfill('0') << ans[i][0] << ":" << setw(2)
		     << setfill('0') << ans[i][1] << endl;
	}
	return 0;
}