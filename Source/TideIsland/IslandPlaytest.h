#pragma once

class AIslandCaptain;

namespace Tide
{
// Engine-rendered integration checks, enabled only by the existing -TideVerify flag.
void RunPlaytest(AIslandCaptain& Captain,float Dt);
}
