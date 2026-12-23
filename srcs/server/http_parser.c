#include "libk.h"
#include "libk_sv.h"

#include "server.h"

bool	k_issgraph(int c)
{
	return  (k_isgraph(c) || c == ' ');
}

// All fields are NULL on error
t_http parse_http(t_ksv req)
{
	t_http	http = {0};

	http.method = req.str;
	k_sv_trim_start(&req, k_isgraph);
	*req.str = 0;
	k_sv_trim_nstart(&req, 1);

	http.path = req.str;
	k_sv_trim_start(&req, k_isgraph);
	*req.str = 0;
	k_sv_trim_nstart(&req, 1);

	http.version = req.str;
	k_sv_trim_start(&req, k_isgraph);
	*req.str = 0;
	k_sv_trim_nstart(&req, 2);

	while (req.len && k_isgraph(*req.str)) {
		char **header_prop = NULL;
		if (k_strcmp(req.str, "Host") == ':')
			header_prop = &http.host;
		else if (k_strcmp(req.str, "Origin") == ':')
			header_prop = &http.origin;
		else if (k_strcmp(req.str, "Content-Type") == ':')
			header_prop = &http.content_type;
		else if (k_strcmp(req.str, "Content-Length") == ':')
			header_prop = &http.content_length;
		else if (k_strcmp(req.str, "Accept") == ':')
			header_prop = &http.accept;
		else if (k_strcmp(req.str, "Referer") == ':')
			header_prop = &http.referer;
		else if (k_strcmp(req.str, "User-Agent") == ':')
			header_prop = &http.user_agent;
		else if (k_strcmp(req.str, "Accept-Encoding") == ':')
			header_prop = &http.accept_encoding;
		else if (k_strcmp(req.str, "Accept-Language") == ':')
			header_prop = &http.accept_language;
		else if (k_strcmp(req.str, "Connection") == ':')
			header_prop = &http.connection;
		else if (k_strcmp(req.str, "Authorization") == ':')
			header_prop = &http.authorization;
		else if (k_strcmp(req.str, "Priority") == ':')
			header_prop = &http.priority;
		else if (k_strcmp(req.str, "Sec-Fetch-Dest") == ':')
			header_prop = &http.sec_fetch_dest;
		else if (k_strcmp(req.str, "Sec-Fetch-Mode") == ':')
			header_prop = &http.sec_fetch_mode;
		else if (k_strcmp(req.str, "Sec-Fetch-Site") == ':')
			header_prop = &http.sec_fetch_site;
		else if (k_strcmp(req.str, "Sec-Fetch-User") == ':')
			header_prop = &http.sec_fetch_user;
		else if (k_strcmp(req.str, "Upgrade-Insecure-Requests") == ':')
			header_prop = &http.upgrade_insecure_requests;
		else
			k_fprintf(2, "%s:%d: ERROR: Unknown header property: %s\n",
				__FILE__, __LINE__, req.str);

		k_sv_trim_start(&req, k_isgraph);
		k_sv_trim_nstart(&req, 1);
		if (header_prop)
			*header_prop = req.str;
		k_sv_trim_start(&req, k_issgraph);
		*req.str = 0;
		k_sv_trim_nstart(&req, 2);
	}
	k_sv_trim_nstart(&req, 2);
	if (req.len)
		http.content = req.str;
	return http;
}
