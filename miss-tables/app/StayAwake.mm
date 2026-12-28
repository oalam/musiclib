#include "app/StayAwake.h"

#import <Foundation/Foundation.h>

namespace misstables::app
{
    void stayAwake()
    {
        // L'activite dure autant que le jeton : il est garde jusqu'a la fin du processus.
        static id<NSObject> activity = nil;
        if (activity == nil)
            activity = [[[NSProcessInfo processInfo]
                beginActivityWithOptions:(NSActivityUserInitiatedAllowingIdleSystemSleep | NSActivityLatencyCritical)
                                  reason:@"instrument joue depuis la MK2, ecrans envoyes a mr-brain"] retain];
    }
}
