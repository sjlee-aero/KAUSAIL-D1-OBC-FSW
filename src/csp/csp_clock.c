#include "csp_clock.h"

#include "FreeRTOS.h"

#define NSEC_SEC 1000000000UL

/* Local time offset */
static csp_timestamp_t utc_offset = {0, 0};

static void clock_get_monotonic(csp_timestamp_t * time) {
	uint32_t clocks = xTaskGetTickCount();
	time->tv_sec = clocks / configTICK_RATE_HZ;
	time->tv_nsec = (clocks % configTICK_RATE_HZ) * (NSEC_SEC/configTICK_RATE_HZ);
}

static int timestamp_add(csp_timestamp_t * base, csp_timestamp_t * add) {

	if (!base || !add)
		return -1;

	base->tv_sec += add->tv_sec;
	if (base->tv_nsec + add->tv_nsec >= NSEC_SEC) {
		base->tv_sec++;
		base->tv_nsec = (base->tv_nsec + add->tv_nsec) % NSEC_SEC;
	} else {
		base->tv_nsec += add->tv_nsec;
	}

	return 0;
}

static int timestamp_diff(csp_timestamp_t * base, csp_timestamp_t * diff) {

	if (!base || !diff)
		return -1;

	base->tv_sec -= diff->tv_sec;
	if (base->tv_nsec >= diff->tv_nsec) {
		base->tv_nsec -= diff->tv_nsec;
	} else {
		base->tv_sec--;
		base->tv_nsec = (base->tv_nsec + NSEC_SEC) - diff->tv_nsec;
	}

	return 0;

}

static int timestamp_copy(csp_timestamp_t * from, csp_timestamp_t * to) {

	if (!from || !to)
		return -1;

	to->tv_sec = from->tv_sec;
	to->tv_nsec = from->tv_nsec;

	return 0;
}

void csp_clock_get_time(csp_timestamp_t * time) {
	/* Get system clock */
	clock_get_monotonic(time);

  if (utc_offset.tv_sec == 0 && utc_offset.tv_nsec == 0) {
	//// TODO Check what to do without RTC companion
		// /* If no utc_offset has been set, try to get it from RTC */
		// struct timestamp_t rtc_time;
		// FM_RTC_GetTime(&rtc_time);

		// /* Offset = RTC - TickTime */
		// timestamp_diff((csp_timestamp_t*)&rtc_time, time);
		// timestamp_copy((csp_timestamp_t*)&rtc_time, &utc_offset);
	}

	/* Add offset */
	timestamp_add(time, &utc_offset);
}

int csp_clock_set_time(const csp_timestamp_t * utc_time) {
  // take a copy
  csp_timestamp_t time = *utc_time;

  /* We also store a backup of the UTC time in the RTC, but this is low precision
	 * So it's only used once at bootup to give an initial time in case no
	 * network time sync node is present. */
	//FM_RTC_SetTime((struct timestamp_t*)&time); //// TODO Check what to do withou the companion chip

	/* Get system clock */
  csp_timestamp_t tick;
	clock_get_monotonic(&tick);

	/* Offset = UTC - TickTime */
	timestamp_diff(&time, &tick);
	timestamp_copy(&time, &utc_offset);

	return CSP_ERR_NONE;
}
