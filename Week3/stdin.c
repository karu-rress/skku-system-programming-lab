#include <stdio.h>

int main(int argc, char *argv[]) {
	char buffer[100];
	fgets(buffer, sizeof buffer, stdin);
	printf("%s\n", buffer);
	return 0;
}
