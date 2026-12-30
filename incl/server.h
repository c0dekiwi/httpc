#ifndef SERVER_H
#define SERVER_H

#include <netinet/in.h>

#include "libk.h"
#include "libk_sv.h"
#include "libk_sb.h"

#include "thread_pool.h"

#define PORT 8000
#define BUFFER_SIZE 1024 * 10

typedef struct sockaddr_in saddr_in_t;

typedef struct http_request
{
	char	*method;
	char	*path;
	char	*version;

	char	*host;
	char	*origin;
	char	*content_type;
	char	*content_length;
	char	*accept;
	char	*accept_language;
	char	*accept_encoding;
	char	*referer;
	char	*user_agent;
	char	*connection;
	char	*authorization;
	char	*priority;
	char	*sec_fetch_dest;
	char	*sec_fetch_mode;
	char	*sec_fetch_site;
	char	*sec_fetch_user;
	char	*upgrade_insecure_requests;

	char	*content;
} t_http_request, t_http;

int		start_server(saddr_in_t *address, int *opt, int port);

t_http	parse_http(t_ksv req);
bool	send_file_to_client(int client_fd, char *filepath);
bool	receive_http(int client_fd, t_ksb *rb);
bool	route_http(int client_fd, t_http http);

bool	http_response_sv(int client_fd, int status, char *reason, char *content_type, t_ksv body);
bool	http_response(int client_fd, int status, char *reason, char *content_type, char *body);

bool	http_response_400(int client_fd);
bool	http_response_404(int client_fd);
bool	http_response_409(int client_fd);
bool	http_response_500(int client_fd);

///////////////////////
bool	http_post_post(int client_fd, t_http http);
///////////////////////

#endif // SERVER_H
