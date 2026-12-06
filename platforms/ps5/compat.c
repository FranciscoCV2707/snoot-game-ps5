/* Compatibilidad con la libc de ps5-payload-sdk (T-881).
 * El SDL2 de ps5-payload-dev usa 4 funciones anchas BSD que los stubs de
 * libSceLibcInternal no exportan (ld.lld: undefined symbol). Se implementan
 * aquí para el enlazado estático, igual que platforms/ps4/compat/. */
#include <wchar.h>
#include <wctype.h>

size_t
wcslcpy(wchar_t *dst, const wchar_t *src, size_t size)
{
	size_t n = 0;
	if (size > 0) {
		while (n + 1 < size && src[n] != L'\0') {
			dst[n] = src[n];
			n++;
		}
		dst[n] = L'\0';
	}
	while (src[n] != L'\0') {
		n++;
	}
	return n;
}

size_t
wcslcat(wchar_t *dst, const wchar_t *src, size_t size)
{
	size_t n = 0;
	size_t m = 0;
	size_t i = 0;
	while (n < size && dst[n] != L'\0') {
		n++;
	}
	while (src[m] != L'\0') {
		m++;
	}
	if (n == size) {
		return size + m;
	}
	while (n + i + 1 < size && src[i] != L'\0') {
		dst[n + i] = src[i];
		i++;
	}
	dst[n + i] = L'\0';
	return n + m;
}

int
wcscasecmp(const wchar_t *a, const wchar_t *b)
{
	wchar_t ca;
	wchar_t cb;
	while (*a != L'\0' && *b != L'\0') {
		ca = towlower(*a);
		cb = towlower(*b);
		if (ca != cb) {
			return ca < cb ? -1 : 1;
		}
		a++;
		b++;
	}
	ca = towlower(*a);
	cb = towlower(*b);
	if (ca == cb) {
		return 0;
	}
	return ca < cb ? -1 : 1;
}

int
wcsncasecmp(const wchar_t *a, const wchar_t *b, size_t n)
{
	size_t i = 0;
	wchar_t ca;
	wchar_t cb;
	while (i < n && a[i] != L'\0' && b[i] != L'\0') {
		ca = towlower(a[i]);
		cb = towlower(b[i]);
		if (ca != cb) {
			return ca < cb ? -1 : 1;
		}
		i++;
	}
	if (i == n) {
		return 0;
	}
	ca = towlower(a[i]);
	cb = towlower(b[i]);
	if (ca == cb) {
		return 0;
	}
	return ca < cb ? -1 : 1;
}
