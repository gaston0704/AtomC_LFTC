// program de testare a analizorului lexical, v1.1

int main()
{
	int i;
	i = 0;
	while (i < 10)
	{
		if (i / 2 == 1)
			puti(i);
		i = i + 1;
	}
	if (4.9 == 49e-1 && 0.49E1 == 2.45 * 2.0)
		puts("yes");
	putc('#');
	puts(""); // pentru \n
	if (4 < 3)
	{
		puts("yes");
	}
	double a = 1.345E9;
	int b = 1349;
	return 0;
}
