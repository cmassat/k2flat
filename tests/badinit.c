/* checksrc.py must find lines 6, 7 and 8 and nothing else: char x[4] = {0}; */
char global[4] = {0};
int main(void)
{
	static int fine[8] = {0};
	unsigned a[8] = {0};
	char b[32] = "", ok[4] = {1, 2};
	for (;;) { const char c[3] = { 7 }; int d[4] = {}; char e[2][2] = {{0}}; }
}
