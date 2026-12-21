#pragma once
#if defined(_WIN32) && (defined(UIUTILS_SHARED) || defined(ST_COMPOSE_SHARED))
#if defined(UIUTILS_BUILDING) || defined(ST_COMPOSE_BUILDING)
#define ST_COMPOSE_API __declspec(dllexport)
#else
#define ST_COMPOSE_API __declspec(dllimport)
#endif
#else
#define ST_COMPOSE_API
#endif

#ifndef UIUTILS_API
#define UIUTILS_API ST_COMPOSE_API
#endif
