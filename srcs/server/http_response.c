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

#include "http_responses.h"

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
				k_fprintf(2, "%s:%d: ERROR: k_sb_resize(): [%d] %s\n",
					__FILE__, __LINE__, errno, strerror(errno));
				return false;
			}
		}

		int w = read(client_fd, &rb->str[rb->len], rb->cap - rb->len);
		if (w < 0) {
			k_fprintf(2, "%s:%d: ERROR: read(): [%d] %s\n",
				__FILE__, __LINE__, errno, strerror(errno));
			return false;
		}
		rb->len += w;
		if (!w) break;
	}
	rb->str[rb->len] = 0;
	if (!k_strstr(rb->str, "\r\n\r\n")) {
		k_fprintf(2, "%s:%d: ERROR: Empty line not found before end of transmission.\n",
			__FILE__, __LINE__);
		return false;
	}

	char *content_length_str = k_strstr(rb->str, "Content-Length: ");
	if (content_length_str) {
		errno = 0;
		size_t expected_len = k_atoul(content_length_str + sizeof("Content-Length:"));
		if (errno) {
			k_fprintf(2, "%s:%d: ERROR: [%d] %s\n", __FILE__, __LINE__, errno, strerror(errno));
			return false;
		}

		char *content_line = k_strstr(rb->str, "\r\n\r\n") + 4;
		expected_len += content_line - rb->str;
		if (!k_sb_resize(rb, expected_len)) {
			k_fprintf(2, "%s:%d: ERROR: k_sb_resize(): [%d] %s\n",
				__FILE__, __LINE__, errno, strerror(errno));
			return false;
		}
//		k_printf("\e[1;35mINFO:\e[0m %zu - %zu[%c] %zu[%c]\n",
//			expected_len, content_line, *content_line, rb->str, *rb->str);

		while (rb->len < expected_len) {
			k_printf("%s:%d: INFO: Missing part of content. Trying to read more.\n",
				__FILE__, __LINE__);

			errno = 0;
			int w = read(client_fd, &rb->str[rb->len], expected_len - rb->len);
			if (w < 0) {
				k_fprintf(2, "%s:%d: ERROR: read(): [%d] %s\n",
					__FILE__, __LINE__, errno, strerror(errno));
				return false;
			}
			rb->len += w;
			rb->str[rb->len] = 0;
			if (!w) break;
		}
		if (rb->len < expected_len) {
			k_fprintf(2, "%s:%d: ERROR: Did not retreive full content before end of transmission.\n",
				__FILE__, __LINE__);
			return false;
		}

//		k_printf("INFO: %ld %zu %s\n\n", expected_len, k_strlen(content_line), content_line);
	}
	rb->str[rb->len] = 0;

	return true;
}

bool send_ksv(int client_fd, t_ksv sv)
{
	size_t	bytes_sent = 0;

	while (bytes_sent < sv.len) {
		errno = 0;
		int w = write(client_fd, &sv.str[bytes_sent], sv.len - bytes_sent);
		if (w < 0) {
			k_fprintf(2, "%s:%d: ERROR: Write: [%d] %s\n",
				__FILE__, __LINE__, errno, strerror(errno));
			return false;
		}
		bytes_sent += w;
	}
	return true;
}

bool http_response_sv(int client_fd, int status, char *reason, char *content_type, t_ksv body)
{
	char	header[BUFFER_SIZE] = {0};

	k_snprintf(header, sizeof(header),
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
	return http_response(client_fd, 400, "Bad Request",
		HTTP400_TYPE, HTTP400_MESSAGE);
}

bool http_response_401(int client_fd)
{
	return http_response(client_fd, 401, "Unauthorized",
		HTTP401_TYPE, HTTP401_MESSAGE);
}

bool http_response_403(int client_fd)
{
	return http_response(client_fd, 403, "Forbidden",
		HTTP403_TYPE, HTTP403_MESSAGE);
}

bool http_response_404(int client_fd)
{
	return http_response(client_fd, 404, "Not found",
		HTTP404_TYPE, HTTP404_MESSAGE);
}

bool http_response_409(int client_fd)
{
	return http_response(client_fd, 409, "Conflict",
		HTTP409_TYPE, HTTP409_MESSAGE);
}

bool http_response_413(int client_fd)
{
	return http_response(client_fd, 413, "Content Too Large",
		HTTP413_TYPE, HTTP413_MESSAGE);
}

// Unsupported Content-Type
bool http_response_415(int client_fd)
{
	return http_response(client_fd, 415, "Unsupported Media Type",
		HTTP415_TYPE, HTTP415_MESSAGE);
}

bool http_response_500(int client_fd)
{
	return http_response(client_fd, 500, "Internal Server Error",
		HTTP500_TYPE, HTTP500_MESSAGE);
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
	bool	retry = true;

_retry:
	errno = 0;
	t_ksb	file = k_read_entire_file(filepath, O_RDONLY);
	if (!file.str) {
		if (errno = ENOENT) {
			if (retry) {
				size_t	len = k_strlen(filepath);
				if (filepath[len - 1] != '/')
					filepath[len++] = '/';
				k_strcpy(&filepath[len], "index.html");
				retry = false;
				goto _retry;
			}
			k_fprintf(2, "%s:%d: ERROR: File does not exist: %s\n",
				__FILE__, __LINE__, filepath);
			http_response_404(client_fd);
		}
		else {
			k_fprintf(2, "%s:%d: ERROR: [%d] %s\n",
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
