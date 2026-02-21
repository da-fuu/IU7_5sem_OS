#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    printf("Вычисление остатка деления от 10. Введите число: \n");
    int number;
    if (scanf("%d", &number) != 1)
    {
        printf("Ошибка ввода!\n");
        exit(1);
    }
    printf("Остаток от деления на 10: %d\n", number % 10);
    exit(0);
}
