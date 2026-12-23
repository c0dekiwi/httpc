#ifndef HTTP_RESPONSES_H
#define HTTP_RESPONSES_H

#define HTTP400_TYPE "application/json"
#define HTTP400_MESSAGE \
		"{"                                                                    \
			"\"success\":false,"                                               \
			"\"error\":{"                                                      \
				"\"code\":400,"                                                \
				"\"message\":\"Invalid request data.\""                        \
			"}"                                                                \
		"}"

#define HTTP401_TYPE "application/json"
#define HTTP401_MESSAGE \
		"{"                                                                    \
			"\"success\":false,"                                               \
			"\"error\":{"                                                      \
				"\"code\":401,"                                                \
				"\"message\":\"Unauthorized.\""                                \
			"}"                                                                \
		"}"

#define HTTP403_TYPE "application/json"
#define HTTP403_MESSAGE \
		"{"                                                                    \
			"\"success\":false,"                                               \
			"\"error\":{"                                                      \
				"\"code\":403,"                                                \
				"\"message\":\"Forbidden.\""                                   \
			"}"                                                                \
		"}"

#define HTTP404_TYPE "application/json"
#define HTTP404_MESSAGE \
		"{"                                                                    \
			"\"success\":false,"                                               \
			"\"error\":{"                                                      \
				"\"code\":404,"                                                \
				"\"message\":\"The requested resource was not found.\""        \
			"}"                                                                \
		"}"

#define HTTP409_TYPE "application/json"
#define HTTP409_MESSAGE \
		"{"                                                                    \
			"\"success\":false,"                                               \
			"\"error\":{"                                                      \
				"\"code\":409,"                                                \
				"\"message\":\"An account with this email already exists.\""   \
			"}"                                                                \
		"}"

#define HTTP413_TYPE "application/json"
#define HTTP413_MESSAGE \
		"{"                                                                    \
			"\"success\":false,"                                               \
			"\"error\":{"                                                      \
				"\"code\":413,"                                                \
				"\"message\":\"Content too large.\""                           \
			"}"                                                                \
		"}"

#define HTTP415_TYPE "applicaton/json"
#define HTTP415_MESSAGE \
		"{"                                                                    \
			"\"success\":false,"                                               \
			"\"error\":{"                                                      \
				"\"code\":415,"                                                \
				"\"message\":\"Unsupported Content-Type.\""                    \
			"}"                                                                \
		"}"

#define HTTP500_TYPE "application/json"
#define HTTP500_MESSAGE \
		"{"                                                                    \
			"\"success\":false,"                                               \
			"\"error\":{"                                                      \
				"\"code\":500,"                                                \
				"\"message\":\"An internal server error occurred.\""           \
			"}"                                                                \
		"}"

#endif // HTTP_RESPONSES_H
