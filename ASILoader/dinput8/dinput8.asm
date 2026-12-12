include Proxy.inc

PROXY_BEGIN <dinput8.dll>, 80004001h	; E_NOTIMPL

PROXY_NAMED DirectInput8Create
PROXY_NAMED DllCanUnloadNow
PROXY_NAMED DllGetClassObject
PROXY_NAMED DllRegisterServer
PROXY_NAMED DllUnregisterServer
PROXY_NAMED GetdfDIJoystick

PROXY_END

END
