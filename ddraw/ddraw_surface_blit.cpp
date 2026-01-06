#include <ddraw/ddraw_surface_blit.hpp>
#include <emmintrin.h>
#include <xmmintrin.h>

//////////////////////////////////////////////////////////////////////////

Void DirectDraw::memoryCopy(Void* target, const Void* source, Int32u size)
{
	// http://www.gamedev.net/topic/502313-special-case---faster-than-memcpy/

	if ((size < 16) || (((Int32u)source & 15) != ((Int32u)target & 15)))
	{
		memcpy(target, source, size);
	}
	else 
	{
		Char* sourcePtr = (Char *)source;
		Char* targetPtr = (Char *)target;

		Int32u count = (16 - ((Int32u)sourcePtr & 15)) & 15;

		for (Int32u index = count; index > 0; --index)
		{
			*targetPtr++ = *sourcePtr++;
		}	

		size -= count;

		__m128i reg0, reg1, reg2, reg3, reg4, reg5, reg6, reg7;

		for (Int32u index = size >> 7; index > 0; --index) {

			_mm_prefetch(sourcePtr + 256, _MM_HINT_NTA);
			_mm_prefetch(sourcePtr + 256 + 64, _MM_HINT_NTA);

			reg0 = _mm_load_si128((__m128i *)(sourcePtr));
			reg1 = _mm_load_si128((__m128i *)(sourcePtr + 16));
			reg2 = _mm_load_si128((__m128i *)(sourcePtr + 32));
			reg3 = _mm_load_si128((__m128i *)(sourcePtr + 48));
			reg4 = _mm_load_si128((__m128i *)(sourcePtr + 64));
			reg5 = _mm_load_si128((__m128i *)(sourcePtr + 80));
			reg6 = _mm_load_si128((__m128i *)(sourcePtr + 96));
			reg7 = _mm_load_si128((__m128i *)(sourcePtr + 112));

			_mm_stream_si128((__m128i *)(targetPtr), reg0);
			_mm_stream_si128((__m128i *)(targetPtr + 16), reg1);
			_mm_stream_si128((__m128i *)(targetPtr + 32), reg2);
			_mm_stream_si128((__m128i *)(targetPtr + 48), reg3);
			_mm_stream_si128((__m128i *)(targetPtr + 64), reg4);
			_mm_stream_si128((__m128i *)(targetPtr + 80), reg5);
			_mm_stream_si128((__m128i *)(targetPtr + 96), reg6);
			_mm_stream_si128((__m128i *)(targetPtr + 112), reg7);

			sourcePtr += 128;
			targetPtr += 128;
		}

		const Int32u sizeOn16 = (size & 0x70);

		switch (sizeOn16 >> 4)
		{
			case 7: reg7 = _mm_load_si128((__m128i *)(sourcePtr + 96));
			case 6:	reg6 = _mm_load_si128((__m128i *)(sourcePtr + 80));
			case 5:	reg5 = _mm_load_si128((__m128i *)(sourcePtr + 64));
			case 4:	reg4 = _mm_load_si128((__m128i *)(sourcePtr + 48));
			case 3:	reg3 = _mm_load_si128((__m128i *)(sourcePtr + 32));
			case 2:	reg2 = _mm_load_si128((__m128i *)(sourcePtr + 16));
			case 1:	reg1 = _mm_load_si128((__m128i *)(sourcePtr));
		}

		switch (sizeOn16 >> 4)
		{
			case 7: _mm_stream_si128((__m128i *)(targetPtr + 96), reg7);
			case 6: _mm_stream_si128((__m128i *)(targetPtr + 80), reg6);
			case 5: _mm_stream_si128((__m128i *)(targetPtr + 64), reg5);
			case 4: _mm_stream_si128((__m128i *)(targetPtr + 48), reg4);
			case 3: _mm_stream_si128((__m128i *)(targetPtr + 32), reg3);
			case 2: _mm_stream_si128((__m128i *)(targetPtr + 16), reg2);
			case 1: _mm_stream_si128((__m128i *)(targetPtr), reg1);
		}

		sourcePtr += sizeOn16;
		targetPtr += sizeOn16;

		for (Int32u index = (size & 15); index > 0; --index)
		{
			*targetPtr++ = *sourcePtr++;
		}
	}
}