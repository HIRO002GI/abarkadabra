#include <stdio.h>
#include <stdlib.h>

int main() {
    int balance = 20000, deposit, withdraw, choice;

    while (1)
    {
        printf("choose 1 for deposit:\n");
        printf("choose 2 for withdraw:\n");
        printf("choose 3 for balance enquiry:\n");
        printf("choose for exit:\n");
        printf("choose correct option option for perform: ");
        scanf("%d", &choice);

        switch (choice)
        {
        case 1:
            printf("enter amount you want to deposit: ");
            scanf("%d", &deposit);
            balance = balance + deposit;
            printf("your updated balance is:%d\n\n", balance);
            break;

        case 2:
            printf("enter amount to withdraw: ");
            scanf("%d", &withdraw);
            if (balance >= withdraw)
            {
                balance = balance - withdraw;
                printf("your updated balnce is:%d\n\n", balance);
            }
            else
            {
                printf("insufficient balance....!\n\n");
            }
            break;

        case 3:
            printf("your account balance is:%d\n\n");
            break;

        case 4:
            exit(0);

        default:
            printf("invalid choice, please try again.\n\n");
        }
    }
    return 0;
}
