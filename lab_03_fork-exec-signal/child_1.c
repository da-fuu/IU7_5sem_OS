#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    printf("Проверка числа на четность. Введите число: \n");
    int number;
    if (scanf("%d", &number) != 1)
    {
        printf("Ошибка ввода!\n");
        exit(1);
    }
    if (number % 2 == 0)
    {
        printf("Число четное\n");
    }
    else
    {
        printf("Число нечетное\n");
    }
    exit(0);
}
