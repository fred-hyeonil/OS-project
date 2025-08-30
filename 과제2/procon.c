#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <stdlib.h>
#include <time.h> // For time(NULL)

#define N_COUNTER 4 // the size of a shared buffer
#define MILLI 1000  // time scale

void mywrite(int n);
int myread();

pthread_mutex_t critical_section; // POSIX mutex
sem_t semWrite, semRead; // POSIX semaphore
int queue[N_COUNTER]; // shared buffer
int wptr; // write pointer for queue[]
int rptr; // read pointer for queue[]

// producer thread function
void* producer(void* arg) { 
  for(int i=0; i<10; i++) {
    mywrite(i); /**** write i into the shared memory ****/
    printf("producer : wrote %d\n", i);

    // sleep m miliseconds
    int m = rand()%10;
    usleep(MILLI*m*10); // m*10
  }
  return NULL;
}

// consumer thread function
void* consumer(void* arg) { 
  for(int i=0; i<10; i++) {
    int n = myread(); /**** read a value from the shared memory ****/
    printf("\tconsumer : read %d\n", n);

    // sleep m miliseconds
    int m = rand()%10; 
    usleep(MILLI*m*10); // m*10 
  }
  return NULL;
}

// write n into the shared memory
void mywrite(int n) { 
  sem_wait(&semWrite); // 비어 있는 슬롯을 기다립니다.
  pthread_mutex_lock(&critical_section); // 뮤텍스를 획득합니다.

  queue[wptr] = n; // 데이터를 씁니다.
  wptr = (wptr + 1) % N_COUNTER; // 쓰기 포인터를 업데이트합니다.

  pthread_mutex_unlock(&critical_section); // 뮤텍스 해제
  sem_post(&semRead); // 슬롯이 채워졌음을 알린다.
}

// read a value from the shared memory
int myread() { 
  int n; // n을 선언
  sem_wait(&semRead); // 채워진 슬롯을 기다립니다.
  pthread_mutex_lock(&critical_section); // 뮤텍스를 획득합니다.

  n = queue[rptr]; // 데이터 읽음
  rptr = (rptr + 1) % N_COUNTER; // 읽기 포인터 업데이트

  pthread_mutex_unlock(&critical_section); // 뮤텍스 해제
  sem_post(&semWrite); // 슬롯 비어 있음을 알린다.
  
  return n;
}

int main() {
  pthread_t t[2]; // thread structure
  srand(time(NULL)); 

  pthread_mutex_init(&critical_section, NULL); // init mutex

  // init semaphore
  sem_init(&semWrite, 0, N_COUNTER); // semWrite를 N_COUNTER로 초기화합니다.
  sem_init(&semRead, 0, 0); // semRead를 0으로 초기화합니다.

  // create the threads for the producer and consumer
  pthread_create(&t[0], NULL, producer, NULL); 
  pthread_create(&t[1], NULL, consumer, NULL); 

  for(int i=0; i<2; i++)
    pthread_join(t[i],NULL); // wait for the threads

  //destroy the semaphores
  sem_destroy(&semWrite);
  sem_destroy(&semRead);

  pthread_mutex_destroy(&critical_section); // destroy mutex
  return 0;
}
