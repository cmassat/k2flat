// What k2lib cannot do: everything through ordinary pointers, across banks.
// tests/run.sh adds bigcode.c, enough code to fill more than one bank.
#include <k2.h>

unsigned big_code(unsigned x);
extern const unsigned big_expect;

static int	failed;
static char	one[60000], two[60000], three[60000];       // more than two banks
static int	numbers[5] = {1, -2, 300, -4000, 32767};    // initialized, writable
static const char * const words[] = {"FLAT", "MEMORY"};
typedef struct Node { struct Node * next; long value; } Node;

static void check(const char * name, bool ok)
{
	printf("%s %s\n", ok ? "ok  " : "BAD ", name);
	failed += !ok;
}

static unsigned long depth(unsigned n)      { return n ? n + depth(n - 1) : 0; }
static int twice(int x)                     { return 2 * x; }
static int negate(int x)                    { return -x; }

static __near char near_data[1000];

int main(void)
{
	init_text();
	check("startup clears variables", !one[0] && !two[30000] && !three[59999]);
	check("startup sets variables", numbers[1] == -2 && numbers[4] == 32767 && !strcmp(words[1], "MEMORY"));

	for (unsigned i = 0; i < 60000u; i += 7)
	{
		one[i] = i; two[i] = i >> 8; three[i] = ~i;
	}
	bool	ok = !near_data[0] && !near_data[999];
	for (unsigned i = 0; i < 1000; i++)
		near_data[i] = i ^ 0x5a;
	for (unsigned i = 0; i < 1000; i++)     // where the linker says it is, not elsewhere
		ok = ok && far_peek((far_t)near_data + i) == (char)(i ^ 0x5a);
	check("near data", ok);
	ok = true;
	for (unsigned i = 0; i < 60000u; i += 7)
		ok = ok && one[i] == (char)i && two[i] == (char)(i >> 8) && three[i] == (char)~i;
	check("three 60000-byte arrays", ok);

	unsigned long	size = 300000ul;
	char		*	block = (char *)sram_alloc(size), * p = block;
	for (unsigned long i = 0; i < size; i += 37, p += 37)
		*p = i ^ i >> 8 ^ i >> 16;
	ok = block != 0;
	for (unsigned long i = 0; i < size; i += 37)
		ok = ok && block[i] == (char)(i ^ i >> 8 ^ i >> 16);
	check("300000-byte block", ok);
	unsigned long	* cross = (unsigned long *)(((far_t)block | 0xffff) - 1);
	*cross = 0x12345678ul;
	check("a long across a bank", *cross == 0x12345678ul && ((char *)cross)[2] == 0x34);
	far_copy((far_t)block + 150000ul, (far_t)block, 140000ul);
	check("far_copy", !memcmp(block + 150000ul, block, 1000) && block[150000ul + 139999ul] == block[139999ul]);
	far_fill((far_t)block, 0x5a, 299999ul);
	check("far_fill", block[0] == 0x5a && block[0x10000ul] == 0x5a && block[299998ul] == 0x5a);
	sram_free((far_t)block);

	Node	*	list = 0;
	for (int i = 0; i < 100; i++)
	{
		Node * n = malloc(sizeof(Node));
		if (!n)
			break;
		n->next = list; n->value = i; list = n;
	}
	long	sum = 0;
	while (list)
	{
		Node * n = list; sum += n->value; list = n->next; free(n);
	}
	check("malloc and free", sum == 4950);

	int		(* const calls[2])(int) = {twice, negate};
	check("function pointers", calls[numbers[0]](21) == -21 && calls[0](21) == 42);
	check("recursion", depth(200) == 20100ul);
	check("code in several banks", big_code(1) == big_expect);
	char	text[40];
	snprintf(text, sizeof(text), "%05u|%-4s|%04lx|%3d", 42u, "ab", 0xbeeful, -7);
	check("printf widths", !strcmp(text, "00042|ab  |beef| -7"));
	k2_printf("%02x %s\n", 7, words[0]);

	init_bitmap();
	unsigned char * pixels = K2_PTR(K2_BITMAP);
	pixels[320 * 204ul + 255] = 77; pixels[320 * 204ul + 256] = 78;     // $04FFFF and $050000
	check("pixels by pointer", bitmap_get(255, 204) == 77 && bitmap_get(256, 204) == 78);
	unsigned	f = frame_count();
	wait_frame(); wait_frame();
	check("frame interrupt", frame_count() - f >= 2 && frame_count() - f < 4);
	show_text();
	if (failed)
		printf("FLATTEST FAILED: %d\n", failed);
	else
		puts("FLATTEST PASSED");
	return 0;
}
