#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>
#include <sys/socket.h>
#include <fcntl.h>

#include "libk.h"
#include "libk_sv.h"
#include "libk_sb.h"
#include "server.h"

bool receive_http(int client_fd, t_ksb *rb)
{
	// TODO: Receive the HTTP request properly.
	// Read the HTTP header until the empty line: \r\n\r\n
	// Take into account the Content-Length property to verify that the packet has been fully read.

	rb->len = 0;
	rb->str[0] = 0;

	while (!k_strstr(rb->str, "\r\n\r\n")) {
		if (rb->len)
			k_printf("%s:%d: INFO: Missing end of header. Trying to read more.\n",
				__FILE__, __LINE__);

		errno = 0;
		if (rb->cap <= rb->len) {
			if (!k_sb_resize(rb, rb->cap * 2)) {
				k_printf("%s:%d: ERROR: k_sb_resize(): [%d] %s\n",
					__FILE__, __LINE__, errno, strerror(errno));
				return false;
			}
		}

		int w = read(client_fd, &rb->str[rb->len], rb->cap - rb->len);
		if (w < 0) {
			k_printf("%s:%d: ERROR: read(): [%d] %s\n",
				__FILE__, __LINE__, errno, strerror(errno));
			return false;
		}
		rb->len += w;
		rb->str[rb->len] = 0;
	}

	char *content_length_str = k_strstr(rb->str, "Content-Length: ");
	k_printf("\nINFO: Content length: %s\n", content_length_str);

	if (content_length_str) {
		errno = 0;
		long expected_length = k_atol(content_length_str + sizeof("Content-Length:"));
		if (expected_length < 0) {
			k_printf("%s:%d: ERROR: Content-Length negative\n", __FILE__, __LINE__);
			return false;
		}
		if (errno) {
			k_printf("%s:%d: ERROR: [%d] %s\n", __FILE__, __LINE__, errno, strerror(errno));
			return false;
		}

		char *content_line = k_strstr(rb->str, "\r\n\r\n") + 4;

		for (size_t clen = k_strlen(content_line); clen < (size_t)expected_length; clen = k_strlen(content_line)) {
			k_printf("%s:%d: INFO: Missing part of content. Trying to read more.\n",
				__FILE__, __LINE__);

			errno = 0;
			if (rb->cap <= rb->len) {
				if (!k_sb_resize(rb, rb->cap * 2)) {
					k_printf("%s:%d: ERROR: k_sb_resize(): [%d] %s\n",
						__FILE__, __LINE__, errno, strerror(errno));
					return false;
				}
			}

			int w = read(client_fd, &rb->str[rb->len], expected_length - clen);
			if (w < 0) {
				k_printf("%s:%d: ERROR: read(): [%d] %s\n",
					__FILE__, __LINE__, errno, strerror(errno));
				return false;
			}
			rb->len += w;
			rb->str[rb->len] = 0;
		}

		k_printf("INFO: %ld %zu %s\n\n", expected_length, k_strlen(content_line), content_line);
	}

	return true;
}

bool send_ksv(int client_fd, t_ksv sv)
{
	size_t	bytes_sent = 0;

	while (bytes_sent < sv.len) {
		errno = 0;
		int w = write(client_fd, &sv.str[bytes_sent], sv.len - bytes_sent);
		if (w < 0) {
			k_printf("%s:%d: ERROR: Write: [%d] %s\n", __FILE__, __LINE__, errno, strerror(errno));
			return false;
		}
		bytes_sent += w;
	}
	return true;
}

bool http_response_sv(int client_fd, int status, char *reason, char *content_type, t_ksv body)
{
	char	header[BUFFER_SIZE] = {0};

	snprintf(header, sizeof(header),
		"HTTP/1.1 %d %s\r\n"
		"Content-Type: %s\r\n"
		"Content-Length: %zu\r\n"
		"Connection: close\r\n"
		"\r\n",
		status, reason, content_type, body.len
	);

	send_ksv(client_fd, k_strtosv(header));
	send_ksv(client_fd, body);
	return true;
}

bool http_response(int client_fd, int status, char *reason, char *content_type, char *body)
{
	return http_response_sv(client_fd, status, reason, content_type, k_strtosv(body));
}

bool http_response_400(int client_fd)
{
	return http_response(client_fd, 400, "Bad Request", "application/json",
		"{"
			"\"success\":false,"
			"\"error\":{"
				"\"code\":400,"
				"\"message\":\"Invalid request data.\""
			"}"
		"}"
	);
}

bool http_response_401(int client_fd)
{
	return http_response(client_fd, 401, "Unauthorized", NULL, NULL);
}

bool http_response_403(int client_fd)
{
	return http_response(client_fd, 403, "Forbidden", NULL, NULL);
}

bool http_response_404(int client_fd)
{
	return http_response(client_fd, 404, "Not found", "application/json",
		"{"
			"\"success\":false,"
			"\"error\":{"
				"\"code\":404,"
				"\"message\":\"The requested resource was not found.\""
			"}"
		"}"
	);
}

bool http_response_409(int client_fd)
{
	return http_response(client_fd, 409, "Conflict", "application/json",
		"{"
			"\"success\":false,"
			"\"error\":{"
				"\"code\":409,"
				"\"message\":\"An account with this email already exists.\""
			"}"
		"}"
	);
}

bool http_response_413(int client_fd)
{
	return http_response(client_fd, 413, "Content Too Large", "plain/text", "");
}

// Unsupported Content-Type
bool http_response_415(int client_fd)
{
	return http_response(client_fd, 415, "Unsupported Media Type", "plain/text", "");
}

bool http_response_500(int client_fd)
{
	return http_response(client_fd, 500, "Internal Server Error", "application/json",
		"{"
			"\"success\":false,"
			"\"error\":{"
				"\"code\":500,"
				"\"message\":\"An internal server error occurred.\""
			"}"
		"}"
	);
}

char *get_mime_type(char *path)
{
	if (k_strstr(path, ".html")) return "text/html";
	if (k_strstr(path, ".css"))  return "text/css";
	if (k_strstr(path, ".js"))   return "application/javascript";
	if (k_strstr(path, ".json")) return "application/json";
	if (k_strstr(path, ".png"))  return "image/png";
	if (k_strstr(path, ".jpg"))  return "image/jpeg";
	if (k_strstr(path, ".svg"))  return "image/svg+xml";
	return "applicaton/octet-stream";
}

bool send_file_to_client(int client_fd, char *filepath)
{
	errno = 0;
	t_ksb	file = k_read_entire_file(filepath, O_RDONLY);
	if (!file.str) {
		if (errno = ENOENT) {
			k_printf("%s:%d: ERROR: File does not exist: %s\n",
				__FILE__, __LINE__, filepath);
			http_response_404(client_fd);
		}
		else {
			k_printf("%s:%d: ERROR: [%d] %s\n",
				__FILE__, __LINE__, errno, strerror(errno));
			http_response_500(client_fd);
		}
		return false;
	}

	if (!http_response_sv(client_fd, 200, "OK", get_mime_type(filepath),
			(t_ksv){.str = file.str, .len = file.len})) {
		k_sb_free(&file);
		return false;
	}
	k_sb_free(&file);
	return true;
}
