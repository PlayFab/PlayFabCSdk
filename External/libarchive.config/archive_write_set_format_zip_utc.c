// Copyright (c) Microsoft Corporation
// Licensed under the MIT license. See LICENSE file in the project root for full license information.

#include <time.h>

// GRTS interprets ZIP DOS timestamps as UTC. Convert them directly in the Windows ZIP writer:
// offsetting the entry's epoch through mktime cannot represent local times in a DST gap and
// also changes the extended UTC timestamp. Keep the CRT's time declarations outside this mapping.
#define localtime_s gmtime_s
#include <archive_write_set_format_zip.c>
