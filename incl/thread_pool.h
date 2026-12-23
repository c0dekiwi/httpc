#ifndef THREAD_POOL_H
#define THREAD_POOL_H

#include <pthread.h>

#define THREAD_COUNT 4
#define QUEUE_SIZE 256

typedef struct thread_pool	t_thread_pool;
typedef struct worker_arg {
	size_t			id;
	t_thread_pool	*pool;
}	t_worker_arg;

typedef struct thread_pool {
	int				sockets[QUEUE_SIZE];

	size_t			head;
	size_t			tail;
	size_t			count;

	bool			shutdown;

	pthread_mutex_t	mutex;
	pthread_cond_t	not_empty;
	pthread_cond_t	not_full;

	t_worker_arg	worker_args[THREAD_COUNT];
	pthread_t		threads[THREAD_COUNT];
}	t_thread_pool;

void	handle_client(int client_fd, size_t thread_id);

bool	pool_submit(t_thread_pool *pool, int client_fd);
bool	pool_init(t_thread_pool *pool);
void	pool_shutdown(t_thread_pool *pool);

#endif // THREAD_POOL_H
