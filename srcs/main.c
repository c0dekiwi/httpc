#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <fcntl.h>

#include "libk.h"
#include "libk_sv.h"
#include "libk_sb.h"

#include "server.h"

t_thread_pool					thread_pool = {0};
static volatile sig_atomic_t	running = 1;
void handle_signal(int signal)
{
	(void)signal;
	running = 0;
	k_printf("\e[0G\e[K\nClosing threads...\n");
	pool_shutdown(&thread_pool);
}

void	handle_client(int client_fd, size_t thread_id)
{
	t_ksb		read_buffer = {0};
	errno = 0;
	if (!k_sb_resize(&read_buffer, BUFFER_SIZE)) {
		k_fprintf(2, "[THREAD %d]%s:%d: ERROR: k_sb_resize(): [%d] %s\n",
			thread_id, __FILE__, __LINE__, errno, strerror(errno));
		return;
	}

	if (!receive_http(client_fd, &read_buffer)) {
		http_response_500(client_fd);
		goto _end;
	}
	k_printf("[THREAD %zu]\n%s\n", thread_id, read_buffer.str);

	t_http http_details = parse_http((t_ksv){.str=read_buffer.str,.len=read_buffer.len});
	if (!http_details.method) {
		k_fprintf(2, "[THREAD %zu]%s:%d: ERROR: Could not parse HTTP request\n",
			thread_id, __FILE__, __LINE__);
		http_response_500(client_fd);
		goto _end;
	}

	if (!route_http(client_fd, http_details))
		k_fprintf(2, "[THREAD %zu]%s:%d: ERROR: Failed routing\n",
			thread_id, __FILE__, __LINE__);
_end:
	close(client_fd);
	k_sb_free(&read_buffer);
}

int main(void)
{
	struct sigaction sa = {0};
	sa.sa_handler = handle_signal;
	sigemptyset(&sa.sa_mask);

	sigaction(SIGINT, &sa, NULL);
	sigaction(SIGTERM, &sa, NULL);



	int				server_fd;
	int				client_fd;
	saddr_in_t		address;

	int	opt = 1;
	server_fd = start_server(&address, &opt, PORT);
	if (server_fd < 0)
		return 1;

	k_printf("Server running at http://localhost:%d\n"
		"Press CTRL+C to stop the server.\n\n", PORT);

	if (!pool_init(&thread_pool)) {
		k_fprintf(2, "%s:%d: ERROR: Failed to initialise thread pool.\n",
			__FILE__, __LINE__);
		k_printf("Stopping server.\n");
		close(server_fd);
		return 1;
	}

	while (running) {
		client_fd = accept(server_fd, NULL, NULL);
		if (client_fd < 0) {
			if (errno == EINTR)
				continue;
			if (!running)
				break;
			k_fprintf(2, "%s:%d: ERROR: accept() failed\n[%d] %s\n",
				__FILE__, __LINE__, errno, strerror(errno));
			continue;
		}

		pool_submit(&thread_pool, client_fd);
//		handle_client(client_fd, 0);
	}
	k_printf("\e[0G\e[KLiberating resources...\n");

	close(server_fd);

	k_printf("Server stopped.\n");
	return 0;
}
