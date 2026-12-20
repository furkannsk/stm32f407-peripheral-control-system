/*
 * ring_buffer.h
 *
 *  Created on: 15 Ara 2026
 *      Author: FURKAN ŞIK
 */

#ifndef INC_RING_BUFFER_H_
#define INC_RING_BUFFER_H_
#define BUFFER_SIZE  128



#include <stdint.h>



typedef struct
{
	uint8_t veri[BUFFER_SIZE]  ;
	volatile uint8_t headindex ;
	volatile uint8_t tailindex ;

}RingBuffer_t  ;

void Init_RB (RingBuffer_t * rb);
uint8_t Push_RB (RingBuffer_t * rn , uint8_t verihead);
uint8_t Pop_RB (RingBuffer_t *,uint8_t *donendeger);




#endif /* INC_RING_BUFFER_H_ */










