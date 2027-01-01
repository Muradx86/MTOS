string db "%d,",0
extern printk
global asm_print

asm:
;	PUSHAD
	LEA DWORD EBX,[string]
	MOV DWORD ECX,[ESP+0x4]
	PUSH ECX
	PUSH EBX
	CALL printk
	POP ECX
	POP EBX
;	POPAD
	RET
	
asm_print:
	PUSH EBP
	MOV EBP,ESP
	MOV EAX,1
	MOV DWORD [EBP-0x4],EAX
.loop:
	PUSH EAX
	CALL asm
	POP EAX
	CMP EAX,20
	JL .loop
	POP EBP
	RET
