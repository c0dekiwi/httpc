#include <string.h>
#include <sys/socket.h>

#include "server.h"
#include "thread_pool.h"

void	*worker(void *arg) {
	t_worker_arg	*warg = (t_worker_arg*)arg;
	t_thread_pool	*pool = warg->pool;

	k_printf("[WORKER %zu] Started.\n", warg->id);
	while (true) {
		pthread_mutex_lock(&pool->mutex);

		while (!pool->count && !pool->shutdown)
			pthread_cond_wait(&pool->not_empty, &pool->mutex);
		if (pool->shutdown && !pool->count) {
			pthread_mutex_unlock(&pool->mutex);
			break;
		}

		int	client_fd = pool->sockets[pool->head];
		pool->head = (pool->head + 1) % QUEUE_SIZE;
		--pool->count;

		pthread_cond_signal(&pool->not_full);
		pthread_mutex_unlock(&pool->mutex);

		handle_client(client_fd, warg->id);
	}
//	k_printf("[WORKER %zu] Stopped.\n", warg->id);

	return NULL;
}

bool	pool_submit(t_thread_pool *pool, int client_fd) {
	pthread_mutex_lock(&pool->mutex);

	while (pool->count == QUEUE_SIZE && !pool->shutdown)
		pthread_cond_wait(&pool->not_full, &pool->mutex);
	if (pool->shutdown) {
		pthread_mutex_unlock(&pool->mutex);
		return false;
	}

	pool->sockets[pool->tail] = client_fd;
	pool->tail = (pool->tail + 1) % QUEUE_SIZE;
	++pool->count;

	pthread_cond_signal(&pool->not_empty);
	pthread_mutex_unlock(&pool->mutex);

	return true;
}

bool	pool_init(t_thread_pool *pool)
{
	*pool = (t_thread_pool){0};

	pthread_mutex_init(&pool->mutex, NULL);
	pthread_cond_init(&pool->not_empty, NULL);
	pthread_cond_init(&pool->not_full, NULL);

	bool	got_error = false;
	int		err = 0;
	for (size_t i = 0; i < THREAD_COUNT; ++i) {
		pool->worker_args[i] = (t_worker_arg){.id = i, .pool = pool};
		err = pthread_create(&pool->threads[i], NULL, worker, &pool->worker_args[i]);
		if (err) {
			pool->worker_args[i].pool = NULL;
			got_error = true;
			k_fprintf(2, "%s:%d: ERROR: Could not create thread: [%d] %s\n",
				__FILE__, __LINE__, err, strerror(err));
		}
	}

	if (got_error) {
		pool_shutdown(pool);
		return false;
	}
	return true;
}

void	pool_shutdown(t_thread_pool *pool)
{
	pthread_mutex_lock(&pool->mutex);

	pool->shutdown = true;

	pthread_cond_broadcast(&pool->not_empty);
	pthread_cond_broadcast(&pool->not_full);

	pthread_mutex_unlock(&pool->mutex);

	for (size_t i = 0; i < THREAD_COUNT; ++i)
		if (pool->worker_args[i].pool)
			pthread_join(pool->threads[i], NULL);

	pthread_mutex_destroy(&pool->mutex);
	pthread_cond_destroy(&pool->not_empty);
	pthread_cond_destroy(&pool->not_full);
}
