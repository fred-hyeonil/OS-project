#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <stdlib.h>
#include <time.h>
#include <stdbool.h> // bool 타입 사용을 위해 추가

#define N_COUNTER 4 // the size of a shared buffer
#define MILLI 1000  // time scale

// Peterson's Algorithm shared variables
volatile bool flag[2]; // volatile: 컴파일러 최적화 방지
volatile int turn;     // volatile: 컴파일러 최적화 방지

// Memory barrier for ensuring sequential processing.
#define barrier() asm volatile("mfence" ::: "memory") // "volatile" 추가하여 컴파일러 최적화 방지, ":::" "memory"는 모든 메모리 액세스가 fence를 통과하도록 지시

// 피터슨의 lock 함수
// pid: 현재 스레드의 ID (0 또는 1)
void software_lock(int pid) {
    int other = 1 - pid; // 상대 스레드 ID

    flag[pid] = true; // 현재 스레드가 임계 구역 진입 의사가 있음을 표시
    turn = other;     // 상대 스레드에게 턴을 넘김
    barrier();        // 메모리 배리어: flag와 turn의 쓰기 순서를 보장

    // 상대 스레드가 임계 구역 진입 의사가 있고,
    // 동시에 상대 스레드에게 턴이 넘어갔으면 대기
    while (flag[other] == true && turn == other) {
        // do nothing (busy-wait)
    }
}

// 피터슨의 unlock 함수
// pid: 현재 스레드의 ID (0 또는 1)
void software_unlock(int pid) {
    barrier();       // 메모리 배리어: 임계 구역 종료 후의 메모리 쓰기 순서를 보장
    flag[pid] = false; // 현재 스레드가 임계 구역을 벗어났음을 표시
}


sem_t semWrite, semRead; // POSIX semaphore
int queue[N_COUNTER]; // shared buffer
int wptr; // write pointer for queue[]
int rptr; // read pointer for queue[]

// 각 스레드에 고유한 ID를 부여하기 위한 구조체
typedef struct {
    int id; // 0 for producer, 1 for consumer
} thread_arg_t;

void mywrite(int n, int pid); // pid를 인자로 받도록 수정
int myread(int pid); // pid를 인자로 받도록 수정

// producer thread function
void* producer(void* arg) { 
  thread_arg_t* t_arg = (thread_arg_t*)arg;
  int pid = t_arg->id; // 스레드 ID (0)

  for(int i=0; i<10; i++) {
    mywrite(i, pid); /**** write i into the shared memory ****/
    printf("producer : wrote %d\n", i);

    // sleep m miliseconds
    int m = rand()%10;
    usleep(MILLI*m*10); // m*10
  }
  return NULL;
}

// consumer thread function
void* consumer(void* arg) { 
  thread_arg_t* t_arg = (thread_arg_t*)arg;
  int pid = t_arg->id; // 스레드 ID (1)

  for(int i=0; i<10; i++) {
    int n = myread(pid); /**** read a value from the shared memory ****/ 
    printf("\tconsumer : read %d\n", n);

    // sleep m miliseconds
    int m = rand()%10; 
    usleep(MILLI*m*10); // m*10 
  }
  return NULL;
}

// write n into the shared memory
// n: 쓸 데이터, pid: 현재 스레드 ID
void mywrite(int n, int pid) { 
  sem_wait(&semWrite); // 비어 있는 슬롯이 생길 때까지 대기
  software_lock(pid); // 임계 구역 진입

  queue[wptr] = n; // 데이터 쓰기
  wptr = (wptr + 1) % N_COUNTER; // 쓰기 포인터 업데이트

  software_unlock(pid); // 임계 구역 벗어남
  sem_post(&semRead); // 채워진 슬롯이 생겼음을 알림
}

// read a value from the shared memory
// pid: 현재 스레드 ID
int myread(int pid) { 
  int n;
  sem_wait(&semRead); // 채워진 슬롯이 생길 때까지 대기
  software_lock(pid); // 임계 구역 진입

  n = queue[rptr]; // 데이터 읽기
  rptr = (rptr + 1) % N_COUNTER; // 읽기 포인터 업데이트

  software_unlock(pid); // 임계 구역 벗어남
  sem_post(&semWrite); // 비어 있는 슬롯이 생겼음을 알림
  
  return n;
}

int main() {
  pthread_t t[2]; // 스레드 구조체 배열
  srand(time(NULL));

  // Peterson's algorithm 변수 초기화
  flag[0] = false; // 0번 스레드의 임계 구역 진입 의사 없음
  flag[1] = false; // 1번 스레드의 임계 구역 진입 의사 없음
  turn = 0; // 초기 턴은 0번 스레드에게 (어떤 값으로 초기화해도 무방)

  // semWrite: 초기 비어있는 슬롯 수 (N_COUNTER)
  // semRead: 초기 채워진 슬롯 수 (0)
  sem_init(&semWrite, 0, N_COUNTER); 
  sem_init(&semRead, 0, 0); 

  // 스레드에 고유한 ID를 전달하기 위한 인자 준비
  thread_arg_t prod_arg = { .id = 0 }; // 생산자 스레드 ID는 0
  thread_arg_t cons_arg = { .id = 1 }; // 소비자 스레드 ID는 1

  // 생산자 및 소비자 스레드 생성
  pthread_create(&t[0], NULL, producer, (void*)&prod_arg); // 생산자 스레드 생성, ID 전달
  pthread_create(&t[1], NULL, consumer, (void*)&cons_arg); // 소비자 스레드 생성, ID 전달

  // 스레드들이 종료될 때까지 대기
  for(int i=0; i<2; i++)
    pthread_join(t[i],NULL); 

  // 세마포어 제거 (리소스 해제)
  sem_destroy(&semWrite);
  sem_destroy(&semRead);

  return 0;
}
