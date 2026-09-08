extern int g;
char *msg;

isok(n)
int n;
{
	if (n > 5)
		return (1);
	return (0);
}

demo(p, n)
char *p;
int n;
{
	int i;
	char buf[8];

	for (i = 0; i < n; i++)
		buf[i] = p[i];
	if (isok(n))
		g = i;
	put(buf, n, 3);
}
