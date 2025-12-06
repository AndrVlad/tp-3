#pragma once

#include "ast.h"

void readEnvironment();

void compileAndWriteResult(void* expr, const char* fileName);