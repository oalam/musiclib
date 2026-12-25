#pragma once

#include "host/ClockFollower.h"

// Le suiveur de clock vit dans libs/host/ depuis que miss-tables s'en sert.
namespace misstrack
{
using ClockFollower = ::host::ClockFollower;
}
