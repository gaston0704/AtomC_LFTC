struct Inner
{
	char c;
};
struct Outer
{
	struct Inner i;
	double d;
};
void test()
{
	struct Outer o;
	o.i.c = 'a';
}

int test(int a, int b, int c) { return a || b && c; }

void fb()
{
	if (1)
		fa();
}
void fa() { fb(); }

int ok(double a, double b)
{
	if (a > b)
		return a;
	else
		return b;
}

double max(double a, double b)
{
	if (a > b)
		return a;
	else
		return b;
}

int len(char s[])
{
	int i;
	i = 0;
	while (s[i])
		i = i + 1;
	return i;
}

void main()
{
	int i;
	i = 10;
	while (i != 0)
	{
		puti(i);
		i = i / 2;
	}
}