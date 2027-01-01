#pragma once

#include "CoreMinimal.h"

namespace FlintFramePace
{
    void Start();
    void Stop();

#if WITH_DEV_AUTOMATION_TESTS
    void BeginPass(int32 Index);
    void AppendMetrics(FString& Csv);
#endif
}
