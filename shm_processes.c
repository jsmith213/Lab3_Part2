#include  <stdio.h>
#include  <stdlib.h>
#include  <sys/types.h>
#include  <sys/ipc.h>
#include  <sys/shm.h>
#include <unistd.h>
#include <sys/wait.h>
#include <time.h>

#ifndef MAX_SLEEP
#define MAX_SLEEP 5
#endif
#define ITERATIONS 25

#define BANK_ACCOUNT 0
#define TURN 1

void ClientProcess(volatile int *ShmPTR);


int  main(int  argc, char *argv[])
{
     int    ShmID;
     volatile int    *ShmPTR;
     pid_t  pid;
     int    status;

     setvbuf(stdout, NULL, _IONBF, 0);

     ShmID = shmget(IPC_PRIVATE, 2 * sizeof(int), IPC_CREAT | 0666);

     if (ShmID < 0) {
          printf("*** shmget error (server) ***\n");
          exit(1);
     }

     ShmPTR = (volatile int *) shmat(ShmID, NULL, 0);
     if ((long) ShmPTR == -1) {
          printf("*** shmat error (server) ***\n");
          exit(1);
     }
     
     ShmPTR[BANK_ACCOUNT] = 0;
     ShmPTR[TURN] = 0;
     

     pid = fork();
     if (pid < 0) {
          printf("*** fork error (server) ***\n");
          exit(1);
     }
     else if (pid == 0) {
          ClientProcess(ShmPTR);
          shmdt((void *) ShmPTR);
          exit(0);
     }

     srand(time(NULL) ^getpid());
     for (int i = 0; i < ITERATIONS; i++){
        int account, balance;
        sleep(rand() % (MAX_SLEEP + 1));
        while (ShmPTR[TURN] != 0);
        __sync_synchronize();
        account = ShmPTR[BANK_ACCOUNT];
        if (account <= 100){
          balance = rand() % 101;
          if (balance % 2 == 0){
            account += balance;
            printf("Dear old Dad: Deposits $%d / Balance = $%d\n", balance, account);
          } else{
            printf("Dear old Dad: Doesn't have any money to give\n");
          }
        } else {
          printf("Dear old Dad: Thinks Student has enough Cash ($%d)\n", account);

        }
        ShmPTR[BANK_ACCOUNT] = account;
        __sync_synchronize();
        ShmPTR[TURN] = 1;
     }

     wait(&status);
     shmdt((void *) ShmPTR);
     shmctl(ShmID, IPC_RMID, NULL);
     return(0);
}

void  ClientProcess(volatile int *ShmPTR)
{
    srand(time(NULL) ^ getpid());
    for (int i = 0; i < ITERATIONS; i++){
        int account, balance;
        sleep(rand() % (MAX_SLEEP + 1));
        while (ShmPTR[TURN] != 1);
        __sync_synchronize();
        account = ShmPTR[BANK_ACCOUNT];
        ShmPTR[TURN] = 1;
        balance = rand() % 51;
        printf("Poor Student needs $%d\n", balance);
        if (balance <= account) {
             account -= balance;
             printf("Poor Student: Withdraws $%d / Balance = $%d\n", balance, account);
        } else {
              printf("Poor Student: Not Enough Cash ($%d)\n", account);
        }
         ShmPTR[BANK_ACCOUNT] = account;
         __sync_synchronize();
         ShmPTR[TURN] = 0;
   }
}