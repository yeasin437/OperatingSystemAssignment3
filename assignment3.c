#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>

#define NORTH 0
#define SOUTH 1

#define MAX_ON_BRIDGE 3
#define MAX_SAME_DIRECTION 3

pthread_mutex_t lock;
pthread_cond_t northCondition;
pthread_cond_t southCondition;

int currentDirection = -1;   // -1 means bridge is empty
int farmersOnBridge = 0;

int northWaiting = 0;
int southWaiting = 0;

int sameDirectionCount = 0;

typedef struct {
    int id;
    int direction;
} Farmer;

const char* getDirectionName(int direction) {
    if (direction == NORTH)
        return "North Tunbridge";
    else
        return "South Tunbridge";
}

int oppositeSideWaiting(int direction) {
    if (direction == NORTH)
        return southWaiting;
    else
        return northWaiting;
}


  // This function checks if a farmer is allowed to enter the bridge.

int canEnterBridge(int direction) {

    // bridge capacity rule
    if (farmersOnBridge >= MAX_ON_BRIDGE)
        return 0;

    // directional flow rule
    if (currentDirection != -1 && currentDirection != direction)
        return 0;

    // fairness rule
    if (sameDirectionCount >= MAX_SAME_DIRECTION &&
        oppositeSideWaiting(direction) > 0)
        return 0;

    return 1;
}


 //  Farmer arrives and waits until it is safe to enter.

void enterBridge(Farmer *farmer) {

    pthread_mutex_lock(&lock);

    printf("%s farmer #%d has arrived at the bridge.\n",
           getDirectionName(farmer->direction), farmer->id);

    if (farmer->direction == NORTH)
        northWaiting++;
    else
        southWaiting++;

    while (!canEnterBridge(farmer->direction)) {
        if (farmer->direction == NORTH)
            pthread_cond_wait(&northCondition, &lock);
        else
            pthread_cond_wait(&southCondition, &lock);
    }

    if (farmer->direction == NORTH)
        northWaiting--;
    else
        southWaiting--;

    currentDirection = farmer->direction;
    farmersOnBridge++;
    sameDirectionCount++;

    printf("%s farmer #%d is traveling on the bridge...\n",
           getDirectionName(farmer->direction), farmer->id);

    pthread_mutex_unlock(&lock);
}

/*
   Farmer leaves the bridge.
   After leaving, the program decides which direction should go next.
*/
void leaveBridge(Farmer *farmer) {

    pthread_mutex_lock(&lock);

    farmersOnBridge--;

    printf("%s farmer #%d has left the bridge.\n",
           getDirectionName(farmer->direction), farmer->id);

    if (farmersOnBridge == 0) {

        /*
           If 3 farmers from one side already crossed
           and the opposite side is waiting, switch direction.
        */
        if (sameDirectionCount >= MAX_SAME_DIRECTION &&
            oppositeSideWaiting(farmer->direction) > 0) {

            sameDirectionCount = 0;

            if (farmer->direction == NORTH) {
                currentDirection = SOUTH;
                pthread_cond_broadcast(&southCondition);
            } else {
                currentDirection = NORTH;
                pthread_cond_broadcast(&northCondition);
            }
        }

        /*
           If fairness switch is not needed,
           allow waiting farmers to continue.
        */
        else if (northWaiting > 0) {
            currentDirection = NORTH;
            pthread_cond_broadcast(&northCondition);
        }
        else if (southWaiting > 0) {
            currentDirection = SOUTH;
            pthread_cond_broadcast(&southCondition);
        }
        else {
            currentDirection = -1;
            sameDirectionCount = 0;
        }
    }

    /*
       If bridge is not empty, allow more farmers
       from the same direction to enter if there is space.
    */
    else {
        if (currentDirection == NORTH)
            pthread_cond_broadcast(&northCondition);
        else
            pthread_cond_broadcast(&southCondition);
    }

    pthread_mutex_unlock(&lock);
}

/*
   This is the function each thread runs.
*/
void* farmerThread(void *arg) {

    Farmer *farmer = (Farmer*) arg;

    enterBridge(farmer);

    sleep((rand() % 3) + 1);

    leaveBridge(farmer);

    return NULL;
}

int main() {

    srand(time(NULL));

    pthread_mutex_init(&lock, NULL);
    pthread_cond_init(&northCondition, NULL);
    pthread_cond_init(&southCondition, NULL);

    int totalFarmers = 12;

    pthread_t threads[12];
    Farmer farmers[12];

    int directions[12] = {
        NORTH, NORTH, NORTH, NORTH,
        SOUTH, SOUTH, SOUTH,
        NORTH, NORTH,
        SOUTH, SOUTH, SOUTH
    };

    for (int i = 0; i < totalFarmers; i++) {
        farmers[i].id = i + 1;
        farmers[i].direction = directions[i];

        pthread_create(&threads[i], NULL, farmerThread, &farmers[i]);

        usleep(200000);
    }

    for (int i = 0; i < totalFarmers; i++) {
        pthread_join(threads[i], NULL);
    }

    pthread_mutex_destroy(&lock);
    pthread_cond_destroy(&northCondition);
    pthread_cond_destroy(&southCondition);

    return 0;
}
