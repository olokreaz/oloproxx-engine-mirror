//    Copyright 2025 olokreZ ( Долгополов Василий Васильевич | Dolgopolov Vasily Vasilievich )
//
//    Licensed under the Apache License, Version 2.0 (the "License");
//    you may not use this file except in compliance with the License.
//    You may obtain a copy of the License at
//
//        http://www.apache.org/licenses/LICENSE-2.0
//
//    Unless required by applicable law or agreed to in writing, software
//    distributed under the License is distributed on an "AS IS" BASIS,
//    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
//    See the License for the specific language governing permissions and
//    limitations under the License.

//
// Created by olokr on 05.02.2025.
//

#include <csetjmp>
#include <cstdint>

extern "C" std::uint64_t GetStackPtr64( )
{
	std::uint64_t stackPtr;
	asm volatile( "mov %%rsp, %0\n\t"
		      "add $0x8, %0"
		      : "=r"( stackPtr ) );
	return stackPtr;
}

extern void Coroutine_Finish( );

extern "C" void SaveNonVolatileRegs( uintptr_t regs[ 8 ] )
{
	asm volatile( "movq %%rbx, (%0)\n\t"
		      "movq %%rbp, 8(%0)\n\t"
		      "movq %%rsi, 16(%0)\n\t"
		      "movq %%rdi, 24(%0)\n\t"
		      "movq %%r12, 32(%0)\n\t"
		      "movq %%r13, 40(%0)\n\t"
		      "movq %%r14, 48(%0)\n\t"
		      "movq %%r15, 56(%0)\n\t"
		      :
		      : "r"( regs )
		      : "memory" );
}

extern "C" [[noreturn]] void Coroutine_Launch_ASM( uint8_t** ppStackHigh, uintptr_t** ppLaunchParentFramePtr, void ( *pfnExec )( void* ), void* pvParam )
{
	asm volatile( "pushq %%r15\n\t"
		      "pushq %%r14\n\t"
		      "pushq %%r13\n\t"
		      "pushq %%r12\n\t"
		      "pushq %%rdi\n\t"
		      "pushq %%rsi\n\t"
		      "pushq %%rbp\n\t"
		      "pushq %%rbx\n\t"
		      "subq $0x28, %%rsp\n\t"
		      "lea 0x70(%%rsp), %%rax\n\t"
		      "movq %%rax, (%0)\n\t"
		      "lea 0x28(%%rsp), %%rax\n\t"
		      "movq %%rax, (%1)\n\t"
		      "movq %3, %%rcx\n\t"
		      "call *%2\n\t"
		      "call \"?Coroutine_Finish@@YAXXZ\"\n\t"
		      :
		      : "r"( ppStackHigh ), "r"( ppLaunchParentFramePtr ), "r"( pfnExec ), "r"( pvParam )
		      : "rax", "rcx", "memory" );
	__builtin_unreachable( );
}

struct _Duplicate_JUMP_BUFFER
{
	unsigned __int64 Frame;
	unsigned __int64 Rbx;
	unsigned __int64 Rsp;
	unsigned __int64 Rbp;
	unsigned __int64 Rsi;
	unsigned __int64 Rdi;
	unsigned __int64 R12;
	unsigned __int64 R13;
	unsigned __int64 R14;
	unsigned __int64 R15;
	unsigned __int64 Rip;
	unsigned long	 MxCsr;
	unsigned short	 FpCsr;
	unsigned short	 Spare;

	SETJMP_FLOAT128 Xmm6;
	SETJMP_FLOAT128 Xmm7;
	SETJMP_FLOAT128 Xmm8;
	SETJMP_FLOAT128 Xmm9;
	SETJMP_FLOAT128 Xmm10;
	SETJMP_FLOAT128 Xmm11;
	SETJMP_FLOAT128 Xmm12;
	SETJMP_FLOAT128 Xmm13;
	SETJMP_FLOAT128 Xmm14;
	SETJMP_FLOAT128 Xmm15;
};

extern "C" [[noreturn]] void Coroutine_LongJmp_Unchecked( std::jmp_buf* buf, int result )
{
	asm volatile( "xor %%rax, %%rax\n\t"
		      "movl %1, %%eax\n\t"
		      "movq (%0), %%rdx\n\t"
		      "movq 8(%0), %%rbx\n\t"
		      "movq 16(%0), %%rsp\n\t"
		      "movq 24(%0), %%rbp\n\t"
		      "movq 32(%0), %%rsi\n\t"
		      "movq 40(%0), %%rdi\n\t"
		      "movq 48(%0), %%r12\n\t"
		      "movq 56(%0), %%r13\n\t"
		      "movq 64(%0), %%r14\n\t"
		      "movq 72(%0), %%r15\n\t"
		      "movq 80(%0), %%r10\n\t"
		      "ldmxcsr 88(%0)\n\t"
		      "fldcw 92(%0)\n\t"
		      "movaps 96(%0), %%xmm6\n\t"
		      "movaps 112(%0), %%xmm7\n\t"
		      "movaps 128(%0), %%xmm8\n\t"
		      "movaps 144(%0), %%xmm9\n\t"
		      "movaps 160(%0), %%xmm10\n\t"
		      "movaps 176(%0), %%xmm11\n\t"
		      "movaps 192(%0), %%xmm12\n\t"
		      "movaps 208(%0), %%xmm13\n\t"
		      "movaps 224(%0), %%xmm14\n\t"
		      "movaps 240(%0), %%xmm15\n\t"
		      "jmp *%%r10\n\t"
		      :
		      : "r"( buf ), "r"( result )
		      : "rax", "rdx", "rbx", "rsp", "rbp", "rsi", "rdi", "r12", "r13", "r14", "r15", "r10", "memory" );
	__builtin_unreachable( );
}
