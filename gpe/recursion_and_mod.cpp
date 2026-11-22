//f(n)=3f(n-1)=4
//f(n)=3^n-2

//費馬小定理
//a^p ≡ a (mod p) if p is a prime number and a ∈ Z
//a^(p-1) ≡ 1 (mod p) if gcd(a,p)=1

//in this question, 3^n - 2 mod (10^9+9),
//10^9+9 is a prime number, let p=10^9+9
//[3^(p-1)]^k ≡ 1^k ≡ 1 (mod p)
//n= k*(p-1) + n%(p-1)
//3^n ≡ 3^(k*(p-1)+n%(p-1)) ≡ [3^(p-1)]^k * 3^(n%(p-1)) ≡ 1^k * 3^(n%(p-1)) (mod p)

#include <iostream>
#include <cmath>

using namespace std;

const long long int P = 1000000009;

long long power(long long base, long long exp)
{
	long long ans = 1;
	base %= P;
	while (exp > 0) {
		if (exp & 1) { // 如果 exp 是奇數
			ans = (ans * base) % P;
		}
		base = (base * base) % P;
		exp >>= 1; // exp /= 2
	}
	return ans;
}

int main()
{
	long long int n;
	while (cin >> n) {
		long long temp = power(3, n % (P - 1));
		long long ans = (temp - 2 + P) % P;
		cout << ans << "\n";
	}
	return 0;
}