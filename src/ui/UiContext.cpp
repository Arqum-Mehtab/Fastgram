#include "UiContext.h"

bool UiContext::pressed(int key) const
{
    return keys.contains(key);
}
