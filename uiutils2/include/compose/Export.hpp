#pragma once
#if defined(_WIN32) && defined(ST_COMPOSE_SHARED)
#if defined(ST_COMPOSE_BUILDING)
#define ST_COMPOSE_API __declspec(dllexport)
#else
#define ST_COMPOSE_API __declspec(dllimport)
#endif
#else
#define ST_COMPOSE_API
#endif
