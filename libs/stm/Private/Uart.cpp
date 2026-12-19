#include "Stm/Uart.h"

#include "Stm/Gpio.h"

#include <libopencm3/cm3/nvic.h>
#include <libopencm3/stm32/rcc.h>
#include <libopencm3/stm32/usart.h>

namespace Stm
{

namespace
{

struct FUartInfo
{
	uint32 Base;
	rcc_periph_clken Clock;
	uint8 Irq;
};

/** Index is the USART number minus one. */
constexpr FUartInfo Uarts[] = {
	{ USART1, RCC_USART1, NVIC_USART1_EXTI25_IRQ },
	{ USART2, RCC_USART2, NVIC_USART2_EXTI26_IRQ },
	{ USART3, RCC_USART3, NVIC_USART3_EXTI28_IRQ },
	{ UART4, RCC_UART4, NVIC_UART4_EXTI34_IRQ },
	{ UART5, RCC_UART5, NVIC_UART5_EXTI35_IRQ },
};
constexpr int32 UartCount = sizeof(Uarts) / sizeof(Uarts[0]);

struct FUartPin
{
	uint8 Number;
	FPin Pin;
	bool bTx;
};

/** STM32F303 datasheet, table "Alternate functions". */
constexpr FUartPin UartPins[] = {
	{ 1, PA9, true },   { 1, PB6, true },   { 1, PC4, true },  { 1, PE0, true },
	{ 1, PA10, false }, { 1, PB7, false },  { 1, PC5, false }, { 1, PE1, false },
	{ 2, PA2, true },   { 2, PA14, true },  { 2, PB3, true },  { 2, PD5, true },
	{ 2, PA3, false },  { 2, PA15, false }, { 2, PB4, false }, { 2, PD6, false },
	{ 3, PB10, true },  { 3, PC10, true },  { 3, PD8, true },
	{ 3, PB11, false }, { 3, PC11, false }, { 3, PD9, false }, { 3, PE15, false },
	{ 4, PC10, true },  { 4, PC11, false },
	{ 5, PC12, true },  { 5, PD2, false },
};

bool HasPin(uint8 Number, FPin Pin, bool bTx)
{
	for (const FUartPin& Entry : UartPins)
	{
		if (Entry.Number == Number && Entry.Pin == Pin && Entry.bTx == bTx)
		{
			return true;
		}
	}
	return false;
}

uint8 FindUart(FPin Tx, FPin Rx)
{
	for (uint8 Number = 1; Number <= UartCount; ++Number)
	{
		if (HasPin(Number, Tx, true) && HasPin(Number, Rx, false))
		{
			return Number;
		}
	}
	Fault("Uart: pins do not match any USART (TX and RX swapped?)");
}

/** Ring buffer: the interrupt handler writes at Head, Read() takes from Tail. */
struct FRxBuffer
{
	uint8 Data[FUart::RxBufferSize];
	volatile uint16 Head;
	volatile uint16 Tail;
};

FRxBuffer GRxBuffers[UartCount] = {};

void OnInterrupt(uint8 Number)
{
	const uint32 Base = Uarts[Number - 1].Base;
	FRxBuffer& Buffer = GRxBuffers[Number - 1];

	if (USART_ISR(Base) & USART_ISR_RXNE)
	{
		const auto Byte = static_cast<uint8>(USART_RDR(Base));
		const auto Next = static_cast<uint16>((Buffer.Head + 1) % FUart::RxBufferSize);
		// When the buffer is full the byte is lost
		if (Next != Buffer.Tail)
		{
			Buffer.Data[Buffer.Head] = Byte;
			Buffer.Head = Next;
		}
	}
	// Overrun and noise flags would otherwise keep the interrupt firing
	USART_ICR(Base) = USART_ICR_ORECF | USART_ICR_FECF | USART_ICR_NCF | USART_ICR_PECF;
}

}

FUart::FUart(FPin Tx, FPin Rx, uint32 Baud)
	: Number(FindUart(Tx, Rx))
	, Base(Uarts[Number - 1].Base)
{
	const FUartInfo& Info = Uarts[Number - 1];
	rcc_periph_clock_enable(Info.Clock);

	// USART1..3 use alternate function 7, UART4 and UART5 use 5
	const uint8 Af = Number <= 3 ? 7 : 5;
	Gpio::ConfigureAlternate(Tx, Af);
	// Keeps the idle (high) level when nothing is connected
	Gpio::ConfigureAlternate(Rx, Af, EPull::Up);

	usart_set_baudrate(Base, Baud);
	usart_set_databits(Base, 8);
	usart_set_stopbits(Base, USART_STOPBITS_1);
	usart_set_parity(Base, USART_PARITY_NONE);
	usart_set_flow_control(Base, USART_FLOWCONTROL_NONE);
	usart_set_mode(Base, USART_MODE_TX_RX);

	usart_enable_rx_interrupt(Base);
	nvic_enable_irq(Info.Irq);
	usart_enable(Base);
}

void FUart::SetBaud(uint32 Baud)
{
	// Let the last byte leave before the bit timing changes
	while (!usart_get_flag(Base, USART_FLAG_TC))
	{
	}
	usart_disable(Base);
	usart_set_baudrate(Base, Baud);
	usart_enable(Base);
}

void FUart::Write(const uint8* Data, int32 Size)
{
	for (int32 Index = 0; Index < Size; ++Index)
	{
		usart_send_blocking(Base, Data[Index]);
	}
}

int32 FUart::Read()
{
	FRxBuffer& Buffer = GRxBuffers[Number - 1];
	if (Buffer.Head == Buffer.Tail)
	{
		return -1;
	}
	const uint8 Byte = Buffer.Data[Buffer.Tail];
	Buffer.Tail = static_cast<uint16>((Buffer.Tail + 1) % RxBufferSize);
	return Byte;
}

void FUart::ClearRx()
{
	FRxBuffer& Buffer = GRxBuffers[Number - 1];
	Buffer.Tail = Buffer.Head;
}

}

// Interrupt handler names are fixed by the libopencm3 vector table
extern "C"
{
void usart1_exti25_isr()
{
	Stm::OnInterrupt(1);
}
void usart2_exti26_isr()
{
	Stm::OnInterrupt(2);
}
void usart3_exti28_isr()
{
	Stm::OnInterrupt(3);
}
void uart4_exti34_isr()
{
	Stm::OnInterrupt(4);
}
void uart5_exti35_isr()
{
	Stm::OnInterrupt(5);
}
}
