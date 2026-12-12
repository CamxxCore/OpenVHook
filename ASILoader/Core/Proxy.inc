option casemap:none

EXTERN ASILoader_EnsureLoaded:PROC
EXTERN g_pluginLoadStarted:DWORD

PUBLIC g_proxyName
PUBLIC g_proxyExports
PUBLIC g_proxyExportsEnd

; symbol follows the GetProcAddress contract: a name pointer, or an ordinal in the low word.
ProxyExport STRUCT
	target QWORD ?
	symbol QWORD ?
ProxyExport ENDS

WIDE_TEXT MACRO text:REQ
	FORC character, <text>
		WORD '&character'
	ENDM
	WORD 0
ENDM

; Opens the export table. Exports the system library lacks return unavailableResult.
PROXY_BEGIN MACRO moduleName:REQ, unavailableResult:REQ
	.const
g_proxyName LABEL WORD
	WIDE_TEXT moduleName

	.data
g_proxyExports LABEL ProxyExport

	.code
ProxyUnavailable PROC
	mov eax, unavailableResult
	ret
ProxyUnavailable ENDP

; rax = ProxyExport of the called export; every argument register is still live.
ProxyForward PROC
	cmp g_pluginLoadStarted, 0
	je ProxyLoadThenForward
	jmp (ProxyExport PTR [rax]).target
ProxyForward ENDP

ProxyLoadThenForward PROC FRAME
	sub rsp, 88h
	.allocstack 88h
	.endprolog
	mov [rsp + 20h], rcx
	mov [rsp + 28h], rdx
	mov [rsp + 30h], r8
	mov [rsp + 38h], r9
	mov [rsp + 40h], rax
	movdqu XMMWORD PTR [rsp + 48h], xmm0
	movdqu XMMWORD PTR [rsp + 58h], xmm1
	movdqu XMMWORD PTR [rsp + 68h], xmm2
	movdqu XMMWORD PTR [rsp + 78h], xmm3
	call ASILoader_EnsureLoaded
	movdqu xmm3, XMMWORD PTR [rsp + 78h]
	movdqu xmm2, XMMWORD PTR [rsp + 68h]
	movdqu xmm1, XMMWORD PTR [rsp + 58h]
	movdqu xmm0, XMMWORD PTR [rsp + 48h]
	mov rax, [rsp + 40h]
	mov r9, [rsp + 38h]
	mov r8, [rsp + 30h]
	mov rdx, [rsp + 28h]
	mov rcx, [rsp + 20h]
	add rsp, 88h
	jmp (ProxyExport PTR [rax]).target
ProxyLoadThenForward ENDP
ENDM

PROXY_EXPORT MACRO thunk:REQ, symbol:REQ
	LOCAL entry
	.data
entry ProxyExport <ProxyUnavailable, symbol>

	.code
	PUBLIC thunk
thunk PROC
	lea rax, entry
	jmp ProxyForward
thunk ENDP
ENDM

; Export resolved by name; the thunk carries the export's own name.
PROXY_NAMED MACRO name:REQ
	LOCAL text
	.const
text BYTE "&name", 0
	PROXY_EXPORT name, text
ENDM

; Export resolved by ordinal; the thunk is named Ordinal<n>.
PROXY_ORDINAL MACRO ordinal:REQ
	PROXY_EXPORT @CatStr( <Ordinal>, <ordinal> ), ordinal
ENDM

PROXY_END MACRO
	.data
g_proxyExportsEnd LABEL ProxyExport
ENDM
