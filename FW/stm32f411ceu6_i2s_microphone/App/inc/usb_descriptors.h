/*
 * The MIT License (MIT)
 *
 * Copyright (c) 2020 Jerzy Kasenbreg
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 *
 */

#ifndef _USB_DESCRIPTORS_H_
#define _USB_DESCRIPTORS_H_

//--------------------------------------------------------------------+
// UAC2 DESCRIPTOR TEMPLATES - FULL-SPEED I2S MICROPHONE
//--------------------------------------------------------------------+

// Physical INMP441 stereo input -> Feature Unit -> USB streaming output.
// Both terminals reference the same programmable internal I2S clock.
#define UAC2_ENTITY_MIC_INPUT_TERMINAL  0x01
#define UAC2_ENTITY_MIC_FEATURE_UNIT    0x02
#define UAC2_ENTITY_MIC_OUTPUT_TERMINAL 0x03
#define UAC2_ENTITY_MIC_CLOCK          0x04
#define MIC_UAC2_STATUS_EP              0x82
#define MIC_UAC2_SAMPLE_RATES           16000u, 22050u, 24000u, 32000u, 44100u, 48000u
#define MIC_UAC2_N_SAMPLE_RATES         6u
#define MIC_UAC2_CHANNEL_CONFIG (AUDIO20_CHANNEL_CONFIG_FRONT_LEFT | AUDIO20_CHANNEL_CONFIG_FRONT_RIGHT)
// Two bits per control: 0b11 = read/write, 0b01 = read-only.
// Master-only mute and volume, no per-channel control advertised.
#define MIC_UAC2_CONTROLS ((AUDIO20_CTRL_RW << AUDIO20_FEATURE_UNIT_CTRL_MUTE_POS) | (AUDIO20_CTRL_RW << AUDIO20_FEATURE_UNIT_CTRL_VOLUME_POS))
#define MIC_UAC2_CLOCK_CONTROLS ((AUDIO20_CTRL_RW << AUDIO20_CLOCK_SOURCE_CTRL_CLK_FRQ_POS) | (AUDIO20_CTRL_R << AUDIO20_CLOCK_SOURCE_CTRL_CLK_VAL_POS))
// Exclude the AC header and standard interrupt endpoint from the AC body.
#define MIC_UAC2_AC_BODY_LEN (TUD_AUDIO20_DESC_CLK_SRC_LEN + TUD_AUDIO20_DESC_INPUT_TERM_LEN + TUD_AUDIO20_DESC_FEATURE_UNIT_LEN(2) + TUD_AUDIO20_DESC_OUTPUT_TERM_LEN)
#define MIC_UAC2_ACTIVE_AS_LEN (TUD_AUDIO20_DESC_STD_AS_LEN + TUD_AUDIO20_DESC_CS_AS_INT_LEN + TUD_AUDIO20_DESC_TYPE_I_FORMAT_LEN + TUD_AUDIO20_DESC_STD_AS_ISO_EP_LEN + TUD_AUDIO20_DESC_CS_AS_ISO_EP_LEN)
#define TUD_AUDIO_MIC_2_CH_2_FORMAT_DESC_LEN (TUD_AUDIO20_DESC_IAD_LEN + TUD_AUDIO20_DESC_STD_AC_LEN + TUD_AUDIO20_DESC_CS_AC_LEN + MIC_UAC2_AC_BODY_LEN + TUD_AUDIO20_DESC_STD_AC_INT_EP_LEN + TUD_AUDIO20_DESC_STD_AS_LEN + 2 * MIC_UAC2_ACTIVE_AS_LEN)

// Active streaming alternate: Type I PCM; sample rates are obtained from the
// Clock Source Entity, not the format descriptor. Full-Speed interval = 1 ms.
#define MIC_UAC2_ACTIVE_AS_DESCRIPTOR(_alt, _bytes, _bits, _epin, _epsize) \
    /* Standard AS Interface Descriptor (4.9.1) */ \
    TUD_AUDIO20_DESC_STD_AS_INT(/*_itfnum*/ ITF_NUM_AUDIO_STREAMING_MIC, /*_altset*/ _alt, /*_nEPs*/ 1, /*_stridx*/ 0), \
    /* Class-Specific AS Interface Descriptor (4.9.2) */ \
    TUD_AUDIO20_DESC_CS_AS_INT(/*_termid*/ UAC2_ENTITY_MIC_OUTPUT_TERMINAL, /*_ctrl*/ AUDIO20_CTRL_NONE, /*_formattype*/ AUDIO20_FORMAT_TYPE_I, /*_formats*/ AUDIO20_DATA_FORMAT_TYPE_I_PCM, /*_nchannelsphysical*/ 2, /*_channelcfg*/ MIC_UAC2_CHANNEL_CONFIG, /*_stridx*/ 0), \
    /* Type I Format Type Descriptor (Audio Data Formats 2.3.1.6) */ \
    TUD_AUDIO20_DESC_TYPE_I_FORMAT(/*_subslotsize*/ _bytes, /*_bitresolution*/ _bits), \
    /* Standard AS Isochronous Audio Data Endpoint (4.10.1.1) */ \
    TUD_AUDIO20_DESC_STD_AS_ISO_EP(/*_ep*/ _epin, /*_attr*/ (TUSB_XFER_ISOCHRONOUS | TUSB_ISO_EP_ATT_ASYNCHRONOUS | TUSB_ISO_EP_ATT_DATA), /*_maxEPsize*/ _epsize, /*_interval*/ 1), \
    /* Class-Specific AS Isochronous Audio Data Endpoint (4.10.1.2) */ \
    TUD_AUDIO20_DESC_CS_AS_ISO_EP(/*_attr*/ AUDIO20_CS_AS_ISO_DATA_EP_ATT_NON_MAX_PACKETS_OK, /*_ctrl*/ AUDIO20_CTRL_NONE, /*_lockdelayunit*/ AUDIO20_CS_AS_ISO_DATA_EP_LOCK_DELAY_UNIT_UNDEFINED, /*_lockdelay*/ 0)

// USB Full-Speed is independent of Audio Class 2.0 (protocol 0x20).
// Asynchronous IN conveys the microphone's own sample timing; no feedback EP.
#define TUD_AUDIO_MIC_2_CH_2_FORMAT_DESCRIPTOR(_stridx, _epin) \
    /* Interface Association Descriptor (IAD): AC + AS interfaces. */ \
    TUD_AUDIO20_DESC_IAD(/*_firstitf*/ ITF_NUM_AUDIO_CONTROL, /*_nitfs*/ 2, /*_stridx*/ 0), \
    /* Standard AC Interface Descriptor (4.7.1): one status endpoint. */ \
    TUD_AUDIO20_DESC_STD_AC(/*_itfnum*/ ITF_NUM_AUDIO_CONTROL, /*_nEPs*/ 1, /*_stridx*/ _stridx), \
    /* Class-Specific AC Interface Header (4.7.2) */ \
    TUD_AUDIO20_DESC_CS_AC(/*_bcdADC*/ 0x0200, /*_category*/ AUDIO20_FUNC_MICROPHONE, /*_totallen*/ MIC_UAC2_AC_BODY_LEN, /*_ctrl*/ AUDIO20_CTRL_NONE), \
    /* Clock Source Descriptor (4.7.2.1): programmable, not USB SOF locked. */ \
    TUD_AUDIO20_DESC_CLK_SRC(/*_clkid*/ UAC2_ENTITY_MIC_CLOCK, /*_attr*/ AUDIO20_CLOCK_SOURCE_ATT_INT_PRO_CLK, /*_ctrl*/ MIC_UAC2_CLOCK_CONTROLS, /*_assocTerm*/ 0, /*_stridx*/ 0), \
    /* Input Terminal Descriptor (4.7.2.4): physical stereo microphone. */ \
    TUD_AUDIO20_DESC_INPUT_TERM(/*_termid*/ UAC2_ENTITY_MIC_INPUT_TERMINAL, /*_termtype*/ AUDIO_TERM_TYPE_IN_GENERIC_MIC, /*_assocTerm*/ 0, /*_clkid*/ UAC2_ENTITY_MIC_CLOCK, /*_nchannelslogical*/ 2, /*_channelcfg*/ MIC_UAC2_CHANNEL_CONFIG, /*_idxchannelnames*/ 0, /*_ctrl*/ AUDIO20_CTRL_NONE, /*_stridx*/ 0), \
    /* Feature Unit Descriptor (4.7.2.8): master controls only. */ \
    TUD_AUDIO20_DESC_FEATURE_UNIT(/*_unitid*/ UAC2_ENTITY_MIC_FEATURE_UNIT, /*_srcid*/ UAC2_ENTITY_MIC_INPUT_TERMINAL, /*_stridx*/ 0, /*_ctrlmaster*/ MIC_UAC2_CONTROLS, /*_ctrlch1*/ 0, /*_ctrlch2*/ 0), \
    /* Output Terminal Descriptor (4.7.2.5): USB streaming, same clock. */ \
    TUD_AUDIO20_DESC_OUTPUT_TERM(/*_termid*/ UAC2_ENTITY_MIC_OUTPUT_TERMINAL, /*_termtype*/ AUDIO_TERM_TYPE_USB_STREAMING, /*_assocTerm*/ 0, /*_srcid*/ UAC2_ENTITY_MIC_FEATURE_UNIT, /*_clkid*/ UAC2_ENTITY_MIC_CLOCK, /*_ctrl*/ AUDIO20_CTRL_NONE, /*_stridx*/ 0), \
    /* Standard AC Interrupt Endpoint (4.8.2.1): six-byte UAC2 message. */ \
    TUD_AUDIO20_DESC_STD_AC_INT_EP(/*_ep*/ MIC_UAC2_STATUS_EP, /*_interval*/ 8), \
    /* Alternate 0: zero bandwidth. */ \
    TUD_AUDIO20_DESC_STD_AS_INT(/*_itfnum*/ ITF_NUM_AUDIO_STREAMING_MIC, /*_altset*/ 0, /*_nEPs*/ 0, /*_stridx*/ 0), \
    /* Alternate 1: 16-bit stereo. */ \
    MIC_UAC2_ACTIVE_AS_DESCRIPTOR(1, CFG_TUD_AUDIO_FUNC_1_FORMAT_1_N_BYTES_PER_SAMPLE_TX, CFG_TUD_AUDIO_FUNC_1_FORMAT_1_RESOLUTION_TX, _epin, CFG_TUD_AUDIO_FUNC_1_FORMAT_1_EP_SZ_IN), \
    /* Alternate 2: packed 24-bit stereo. */ \
    MIC_UAC2_ACTIVE_AS_DESCRIPTOR(2, CFG_TUD_AUDIO_FUNC_1_FORMAT_2_N_BYTES_PER_SAMPLE_TX, CFG_TUD_AUDIO_FUNC_1_FORMAT_2_RESOLUTION_TX, _epin, CFG_TUD_AUDIO_FUNC_1_FORMAT_2_EP_SZ_IN)

#endif /* _USB_DESCRIPTORS_H_ */
