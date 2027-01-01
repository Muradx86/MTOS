global arbitrary

arbitrary:
	MOV SP,0x7C00
	XOR BP,BP
	XOR AX,AX
	MOV SS,AX
	MOV AX,0xB800
	MOV ES,AX
	XOR DI,DI
	CLI
	CLD

	MOV CX,80*25
	MOV AX,"M"|(0x04<<8)
	DW 0xABF3 ;machine inst: rep stosw 16-bit.
	JMP SLEEP_CPU
	
print:
	LODSB
	TEST AL,AL
	JZ done
	MOV BYTE [ES:DI],AL
	INC DI
	MOV BYTE [ES:DI],0x04
	INC DI
	JMP print
done:
	ADD DI,160-17
	RET

SLEEP_CPU:
	HLT
	JMP SLEEP_CPU

