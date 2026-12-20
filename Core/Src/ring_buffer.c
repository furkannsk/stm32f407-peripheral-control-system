/*
 * ring_buffer.c
 *
 *  Created on: 15 Ara 2026
 *      Author: FURKAN ŞIK
 */
#include "ring_buffer.h"
 	 void Init_RB (RingBuffer_t * rb)
 	 	 {
 		 	 rb->headindex =0;
 		 	 rb->tailindex =0;
 	 	 }

 	uint8_t Push_RB (RingBuffer_t * rn  , uint8_t verihead)
		 {
 			 uint8_t next_head = (rn->headindex+1)%BUFFER_SIZE ;
 			 if(next_head==rn->tailindex)
 			 {
 				return 0;
 			 }
 			 else
 			 {
 				rn->veri[rn->headindex] =verihead ;
 				rn->headindex =next_head;
 				return 1;
 			 }
		 }

 	uint8_t Pop_RB (RingBuffer_t * rn,uint8_t *donendeger)
 	{
 		if(rn->headindex == rn->tailindex)
 		{
 			return 0;
 		}
 		else
 		{
 			*donendeger=rn->veri[rn->tailindex];
 			rn->tailindex = (rn->tailindex+1)%BUFFER_SIZE ;
 			return 1;
 		}
 	}







