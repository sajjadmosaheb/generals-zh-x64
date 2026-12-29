/*
** [local-build patch] Minimal afxres.h shim.
** The MFC header is not needed by this resource script; it only pulls in the
** standard Windows resource definitions. Redirect to the Windows SDK's
** winres.h so the RC compiles without an MFC dependency.
*/
#pragma once
#include "winres.h"
