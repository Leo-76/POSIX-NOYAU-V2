#ifndef PX_SHMNAME_H
#define PX_SHMNAME_H

#define PX_SHM_PATH 272

/* Maps a shared memory object name to its file in /dev/shm. */
int px_shm_path(const char *name, char path[PX_SHM_PATH]);

#endif
