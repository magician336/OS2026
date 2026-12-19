#include <stdio.h>
#include <monitor.h>
#include <kmalloc.h>
#include <assert.h>


// Initialize monitor.
void     
monitor_init (monitor_t * mtp, size_t num_cv) {
    int i;
    assert(num_cv>0);
    mtp->next_count = 0;
    mtp->cv = NULL;
    sem_init(&(mtp->mutex), 1); //unlocked
    sem_init(&(mtp->next), 0);
    mtp->cv =(condvar_t *) kmalloc(sizeof(condvar_t)*num_cv);
    assert(mtp->cv!=NULL);
    for(i=0; i<num_cv; i++){
        mtp->cv[i].count=0;
        sem_init(&(mtp->cv[i].sem),0);
        mtp->cv[i].owner=mtp;
    }
}

// Free monitor.
void
monitor_free (monitor_t * mtp, size_t num_cv) {
    kfree(mtp->cv);
}

//lab7 function1 2411046

/*
 * Mesa/Hoare-style monitor condition-variable implementation used by this
 * lab.  The monitor's `next` semaphore gives priority to a signaling thread
 * that has temporarily yielded the monitor to the awakened waiter.
 */
void
cond_wait(condvar_t *cvp) {
    monitor_t *mtp = cvp->owner;

    cvp->count ++;
    if (mtp->next_count > 0) {
        up(&mtp->next);
    }
    else {
        up(&mtp->mutex);
    }

    down(&cvp->sem);
    cvp->count --;
}

void
cond_signal(condvar_t *cvp) {
    monitor_t *mtp = cvp->owner;

    if (cvp->count > 0) {
        mtp->next_count ++;
        up(&cvp->sem);
        down(&mtp->next);
        mtp->next_count --;
    }
}
