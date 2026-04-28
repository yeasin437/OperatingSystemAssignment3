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
pthread_cond_t north_cond;
pthread_cond_t south_cond;

int current_direction = -1; // -1 = none
int farmers_on_bridge = 0;

int north_waiting = 0;
int south_waiting = 0;

int consecutive_crossings = 0;

typedef struct {
    int id;
    int direction;
} Farmer;

const char* direction_name(int direction) {
    return (direction == NORTH) ? "North Tunbridge" : "South Tunbridge";
}

int opposite_waiting(int direction) {
    return (direction == NORTH) ? south_waiting : north_waiting;
}

int can_enter(int direction) {
    if (farmers_on_bridge >= MAX_ON_BRIDGE)
        return 0;

    if (current_direction != -1 && current_direction != direction)
        return 0;

    if (consecutive_crossings >= MAX_SAME_DIRECTION && opposite_waiting(direction) > 0)
        return 0;

    return 1;
}

void enter_bridge(Farmer* farmer) {
    pthread_mutex_lock(&lock);

    printf("%s farmer #%d has arrived at the bridge.\n",
           direction_name(farmer->direction), farmer->id);

    if (farmer->direction == NORTH) {
        north_waiting++;
        while (!can_enter(NORTH))
            pthread_cond_wait(&north_cond, &lock);
        north_waiting--;
    } else {
        south_waiting++;
        while (!can_enter(SOUTH))
            pthread_cond_wait(&south_cond, &lock);
        south_waiting--;
    }

    current_direction = farmer->direction;
    farmers_on_bridge++;
    consecutive_crossings++;

    printf("%s farmer #%d is traveling on the bridge...\n",
           direction_name(farmer->direction), farmer->id);

    pthread_mutex_unlock(&lock);
}

void leave_bridge(Farmer* farmer) {
    pthread_mutex_lock(&lock);

    farmers_on_bridge--;

    printf("%s farmer #%d has left the bridge.\n",
           direction_name(farmer->direction), farmer->id);

    if (farmers_on_bridge == 0) {
        if (opposite_waiting(farmer->direction) > 0 &&
            consecutive_crossings >= MAX_SAME_DIRECTION) {

            consecutive_crossings = 0;

            if (farmer->direction == NORTH) {
                current_direction = SOUTH;
                pthread_cond_broadcast(&south_cond);
            } else {
                current_direction = NORTH;
                pthread_cond_broadcast(&north_cond);
            }

        } else if (north_waiting > 0) {
            current_direction = NORTH;
            pthread_cond_broadcast(&north_cond);

        } else if (south_waiting > 0) {
            current_direction = SOUTH;
            pthread_cond_broadcast(&south_cond);

        } else {
            current_direction = -1;
            consecutive_crossings = 0;
        }
    } else {
        if (current_direction == NORTH)
            pthread_cond_broadcast(&north_cond);
        else
            pthread_cond_broadcast(&south_cond);
    }

    pthread_mutex_unlock(&lock);
}

void* farmer_thread(void* arg) {
    Farmer* farmer = (Farmer*) arg;

    enter_bridge(farmer);

    sleep(rand() % 4); // simulate crossing time

    leave_bridge(farmer);

    return NULL;
}

int main() {
    srand(time(NULL));

    pthread_mutex_init(&lock, NULL);
    pthread_cond_init(&north_cond, NULL);
    pthread_cond_init(&south_cond, NULL);

    int total_farmers = 12;

    pthread_t threads[12];
    Farmer farmers[12];

    int directions[12] = {
        NORTH, NORTH, NORTH, NORTH,
        SOUTH, SOUTH, SOUTH,
        NORTH, NORTH,
        SOUTH, SOUTH, SOUTH
    };

    for (int i = 0; i < total_farmers; i++) {
        farmers[i].id = i + 1;
        farmers[i].direction = directions[i];

        pthread_create(&threads[i], NULL, farmer_thread, &farmers[i]);

        usleep(200000); // small delay for better output
    }

    for (int i = 0; i < total_farmers; i++) {
        pthread_join(threads[i], NULL);
    }

    pthread_mutex_destroy(&lock);
    pthread_cond_destroy(&north_cond);
    pthread_cond_destroy(&south_cond);

    return 0;
}
