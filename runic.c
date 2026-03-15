// Rusanu Calin 
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define M_PI 3.14159265358979323846

struct regula {
	char initial;
    // de derivat
	char *nou;
    // derivata
};

struct pixel {
	unsigned char r;
	unsigned char g;
	unsigned char b;
};

struct transf {
	char *axioma;
	int numar_reguli;
	struct regula *reguli;
	char nume_fisier[256];
	int w, h;
	int tip; // 1 = LSYSTEM 2 = LOAD
	struct pixel *pixeli;
	int ok; // vf aditionala pt undo/redo
	char *nume_font;
};

int func_free(struct transf *istoric, int maxim_incarcat)
{
	for (int i = 0; i <= maxim_incarcat; i++) {
		if (istoric[i].reguli) {
			for (int j = 0; j < istoric[i].numar_reguli; j++) {
				if (istoric[i].reguli[j].nou) {
					free(istoric[i].reguli[j].nou);
				}
			}
			free(istoric[i].reguli);
		}
		if (istoric[i].axioma)
			free(istoric[i].axioma);

		if (istoric[i].pixeli)
			free(istoric[i].pixeli);

		if (istoric[i].nume_font)
			free(istoric[i].nume_font);
	}
	free(istoric);
	return 0;
}

int verificare_tip(struct transf *istoric, int index_curent, int cautat)
{
	int copy = -1;
	for (int i = index_curent; i >= 0; i--) {
		if (istoric[i].tip == cautat) {
			copy = i;
			break;
		}
	}
	return copy;
}

void freesiplus(struct transf *istoric, int *index_curent, int *maxim_incarcat)
{
	// free in viitor pentru REDO
	for (int i = *index_curent + 1; i <= *maxim_incarcat; i++) {
		if (istoric[i].reguli) {
			for (int j = 0; j < istoric[i].numar_reguli; j++) {
				if (istoric[i].reguli[j].nou)
					free(istoric[i].reguli[j].nou);
			}
			free(istoric[i].reguli);
		}
		if (istoric[i].axioma)
			free(istoric[i].axioma);

		if (istoric[i].pixeli)
			free(istoric[i].pixeli);

		if (istoric[i].nume_font)
			free(istoric[i].nume_font);
	}

	(*index_curent)++; // urmatorul indice
	*maxim_incarcat = *index_curent; // updatez cate lucruri au fost incarcate
}

void draw_pixel(struct transf n, int x, int y, unsigned char r,
				unsigned char g, unsigned char b)
{
	if (x >= 0 && x < n.w && y >= 0 && y < n.h) {
		// modificare indice de start pentru ca incepe din stanga jos
		int inv = n.h - 1 - y;
		int index = inv * n.w + x;

		n.pixeli[index].r = r;
		n.pixeli[index].g = g;
		// pun piexelii ce trebuie colorati in structura de desen
		n.pixeli[index].b = b;
	}
}

void draw_line(struct transf n, int x0, int y0, int x1, int y1,
			   unsigned char r, unsigned char g, unsigned char b)
{
	int dx = abs(x1 - x0);
	int sx = -1;

	if (x0 < x1)
		sx = 1;

	int dy = (-1) * abs(y1 - y0);
	int sy = -1;

	if (y0 < y1)
		sy = 1;

	int err = dx + dy;

	while (1) {
		draw_pixel(n, x0, y0, r, g, b);

		if (x0 == x1 && y0 == y1)
			break;

		int e2 = 2 * err;
		if (e2 >= dy) {
			err += dy;
			x0 += sx;
		}
		if (e2 <= dx) {
			err += dx;
			y0 += sy;
		}
	}
} // algoritm Bresenham

void redo(int *index_curent, int *maxim_incarcat,
		  struct transf *istoric)
{
	if (*index_curent < *maxim_incarcat) {
		(*index_curent)++;
	}
	if (*index_curent >= 0 && istoric[*index_curent].tip == 1) {
		printf("Loaded %s (L-system with %d rules)\n",
			   istoric[*index_curent].nume_fisier,
			   istoric[*index_curent].numar_reguli);
	} else if (*index_curent >= 0 && istoric[*index_curent].tip == 2 &&
			   istoric[*index_curent].ok == 0) {
		printf("Loaded %s (PPM image %dx%d)\n",
			   istoric[*index_curent].nume_fisier,
			   istoric[*index_curent].w, istoric[*index_curent].h);
	} else if (*index_curent >= 0 && istoric[*index_curent].tip == 3 &&
			   istoric[*index_curent].ok == 2) {
		printf("Loaded %s (bitmap font%s)\n",
			   istoric[*index_curent].nume_fisier,
			   istoric[*index_curent].nume_font);
	} else if (*index_curent >= 0 && istoric[*index_curent].tip == 2 &&
			   istoric[*index_curent].ok == 1) {
		printf("Drawing done\n");
	} else if (*index_curent >= 0 && istoric[*index_curent].tip == 2 &&
			   istoric[*index_curent].ok == 2) {
		printf("Text written\n");
	}
}

void load(int *index_curent, int *maxim_incarcat, FILE *f,
		  struct transf *istoric, char fisier[256])
{
	freesiplus(istoric, index_curent, maxim_incarcat);

	struct transf imagine;
	char useless[3]; // retine P6 din fisiere (primul rand)
	strcpy(imagine.nume_fisier, fisier); // retin numele fisierului
	fscanf(f, "%s", useless);
	fscanf(f, "%d %d", &imagine.w, &imagine.h);
	fscanf(f, "%s", useless);
	fscanf(f, " ");
    // skip \n din fisier
	imagine.pixeli = calloc(imagine.w * imagine.h, sizeof(struct pixel));
	fread(imagine.pixeli, sizeof(struct pixel), imagine.w * imagine.h, f);
	// nr pixeli = latimea * lungimea imaginii

	imagine.axioma = NULL;
	imagine.reguli = NULL;
	imagine.numar_reguli = 0;
	imagine.tip = 2;
	imagine.ok = 0;
	// scriu manual in istoric ce nu am specificat in imagine
	imagine.nume_font = NULL;
	istoric[*index_curent] = imagine;

	printf("Loaded %s (PPM image %dx%d)\n", fisier, imagine.w, imagine.h);
}

void lsystem(int *index_curent, int *maxim_incarcat, FILE *f,
			 struct transf *istoric, char fisier[256])
{
	freesiplus(istoric, index_curent, maxim_incarcat);

	struct transf n;
	strcpy(n.nume_fisier, fisier);
	n.axioma = calloc(256, sizeof(char));
	fscanf(f, "%s %d", n.axioma, &n.numar_reguli);
	n.reguli = calloc(n.numar_reguli, sizeof(struct regula));

	for (int i = 0; i < n.numar_reguli; i++) {
		n.reguli[i].nou = calloc(1000, sizeof(char));
		fscanf(f, " %c %s", &n.reguli[i].initial, n.reguli[i].nou);
	}
	n.tip = 1;
	n.ok = 0;
	n.nume_font = NULL;
	istoric[*index_curent] = n;
	istoric[*index_curent].pixeli = NULL;
	printf("Loaded %s (L-system with %d rules)\n", fisier, n.numar_reguli);
}

char *derivare(int p, struct transf n, int vf)
{
	char *deriv = calloc((strlen(n.axioma) + 1), sizeof(char));
	strcpy(deriv, n.axioma); // deriv este ce trebuie derivat
	scanf("%d", &p);

	for (int i = 0; i < p; i++) {
		int capacitate_urm = 1000; // in caz ca trec peste ce am alocat
		int lungime_urm = 0;
		// pentru realocare
		char *urm = calloc(capacitate_urm, sizeof(char));
		int len_deriv = strlen(deriv);
		for (int j = 0; j < len_deriv; j++) {
			char *de_adaugat = NULL;
			// in caz ca caracterul gasit nu are derivata
			char simbol[2] = {deriv[j], '\0'};

			for (int k = 0; k < n.numar_reguli; k++) {
				if (deriv[j] == n.reguli[k].initial) {
					de_adaugat = n.reguli[k].nou; // caut caractere derivabile
					break;
				}
			}
			// daca nu am gasit caractere derivabile
			// de_adaugat devine caracterul nederivabil
			if (!de_adaugat) {
				de_adaugat = simbol;
			}
			int len_de_adaugat = strlen(de_adaugat);
			// daca depasesc memoria o cresc
			while (lungime_urm + len_de_adaugat >= capacitate_urm) {
				// cresc memoria alocata daca este prea putina
				capacitate_urm *= 2;
				char *temp = realloc(urm, capacitate_urm * sizeof(char));
				urm = temp;
			}

			// pun in urm sirul creat dupa derivare
			memcpy(urm + lungime_urm, de_adaugat, len_de_adaugat);
			lungime_urm += len_de_adaugat;
		}
		urm[lungime_urm] = '\0'; // adaug ultimul termen pentru oprire
		free(deriv);
		deriv = urm; // copiez in deriv urmatorul sir si procesul se repeta
	}
	if (vf == 1) { // vf este folosit in functie de input
		printf("%s\n", deriv);
		free(deriv);
	} else if (vf == 0) {
		return deriv;
	}
	return NULL;
}

void turtle(int *index_curent, int *maxim_incarcat, struct transf *istoric,
			int copy, int copy1)
{
	int der;
	int rt, gt, bt;
	unsigned char r, g, b;
	double x, y, pasd, unghi, pasu;

	scanf("%lf %lf %lf %lf %lf %d %d %d %d", &x, &y, &pasd, &unghi, &pasu,
		  &der, &rt, &gt, &bt);

	r = (unsigned char)rt;
	g = (unsigned char)gt;
	// transform in unsigned char pentru ca am nevoie de un singur octet
	b = (unsigned char)bt;

	freesiplus(istoric, index_curent, maxim_incarcat); // free pt REDO

	istoric[*index_curent].tip = 2;
	istoric[*index_curent].ok = 1;
	istoric[*index_curent].w = istoric[copy1].w;
	istoric[*index_curent].h = istoric[copy1].h;
	istoric[*index_curent].nume_font = NULL;
	istoric[*index_curent].reguli = NULL;
	istoric[*index_curent].axioma = NULL;

	int nrpixeli = istoric[*index_curent].w * istoric[*index_curent].h;
	istoric[*index_curent].pixeli = calloc(nrpixeli, sizeof(struct pixel));
	memcpy(istoric[*index_curent].pixeli, istoric[copy1].pixeli,
		   nrpixeli * sizeof(struct pixel));

	char *rezultat = derivare(der, istoric[copy], 0);

	double xc = x;
	double yc = y;
	double unghic = unghi;
	double vx[100], vy[100], u[100];
	int size = 0;
	// coordonatele, unghiul, vectorii si size-ul vectorilor de start

	for (size_t i = 0; i < strlen(rezultat); i++) {
		if (rezultat[i] == 'F') {
			// coordonate carteziene pentru desen
			double xn = xc + pasd * cos(unghic * M_PI / 180);
			double yn = yc + pasd * sin(unghic * M_PI / 180);
			draw_line(istoric[*index_curent], (int)round(xc), (int)round(yc),
					  (int)round(xn), (int)round(yn), r, g, b);
			// dau round si convertesc la int pentru coordonate
			xc = xn;
			yc = yn;
			// mut cursorul la coordonatele pana la care am desenat si continui
		} else if (rezultat[i] == '+') {
			unghic += pasu; // maresc cu pas unghiular daca intalnesc plus
		} else if (rezultat[i] == '-') {
			unghic -= pasu; // scad cu pas unghiular daca intalnesc minus
		} else if (rezultat[i] == '[') {
			vx[size] = xc;
			vy[size] = yc;
			u[size] = unghic;
			size++;
			// adaug datele in vectori si cresc sizeul
		} else if (rezultat[i] == ']' && size > 0) { // scot ultimul ]
			size--;
			xc = vx[size];
			yc = vy[size];
			unghic = u[size];
			vx[size] = 0;
			vy[size] = 0;
			u[size] = 0;
		}
	}
	printf("Drawing done\n");
	free(rezultat);
}

void save(int *index_curent, struct transf *istoric)
{
	char fisier_save[256];
	scanf("%s", fisier_save);
	int copy = -1;
	for (int i = *index_curent; i >= 0; i--) { // caut ultima imagine
		if (istoric[i].tip == 2) {
			copy = i;
			break;
		}
	}
	if (copy == -1) {
		printf("No image loaded\n");
	} else {
		FILE *f = fopen(fisier_save, "wb");

		fprintf(f, "P6\n%d %d\n255\n", istoric[copy].w, istoric[copy].h);
		// primul rand este P6, dupa latimea si lungimea imaginii, apoi 255

		fwrite(istoric[copy].pixeli, sizeof(struct pixel),
			   istoric[copy].w * istoric[copy].h, f);
		// scriu pixelii in fisier (desenz)

		fclose(f);
		printf("Saved %s\n", fisier_save);
	}
}

void font(struct transf *istoric, int *index_curent, int *maxim_incarcat,
		  FILE *f, char fisier_font[256])
{
	freesiplus(istoric, index_curent, maxim_incarcat);

	istoric[*index_curent].tip = 3;
	istoric[*index_curent].ok = 2;
	strcpy(istoric[*index_curent].nume_fisier, fisier_font);

	istoric[*index_curent].nume_font = calloc(100000, sizeof(char));
	char nume_font1[100000], useless_font[256];

	while (fscanf(f, "%s", useless_font) == 1) {
		if (strcmp(useless_font, "FONT") == 0) {
			fgets(nume_font1, sizeof(nume_font1), f); // fgets pt pana la \n
			nume_font1[strlen(nume_font1) - 1] = '\0'; // inlocuiesc \n cu \0
			// tin minte in istoric
			strcpy(istoric[*index_curent].nume_font, nume_font1);
			break;
		}
	}
	printf("Loaded %s (bitmap font%s)\n", fisier_font, nume_font1);
}

void type(struct transf *istoric, int *index_curent, int *maxim_incarcat,
		  FILE *f, int copy)
{
	char string[256] = "";
	int x, y, r, g, b;
	scanf(" \"%255[^\"]\" %d %d %d %d %d", string, &x, &y, &r, &g, &b);
	// citesc pana la ghilimea fara sa o iau in string
	freesiplus(istoric, index_curent, maxim_incarcat);

	istoric[*index_curent].tip = 2;
	istoric[*index_curent].ok = 2;
	istoric[*index_curent].w = istoric[copy].w;
	istoric[*index_curent].h = istoric[copy].h;
	istoric[*index_curent].nume_font = NULL;

	int nrpixeli = istoric[*index_curent].w * istoric[*index_curent].h;
	istoric[*index_curent].pixeli = calloc(nrpixeli, sizeof(struct pixel));
	memcpy(istoric[*index_curent].pixeli, istoric[copy].pixeli,
		   nrpixeli * sizeof(struct pixel));

	char encoding[256];
	int dwx, dwy, bbw, bbh, bbxoff, bbyoff;
	int xcurent = x;
	int ycurent = y;
	for (size_t i = 0; i < strlen(string); i++) {
		rewind(f); // la fiecare litera reiau fisierul de la inceput
		int gasit = 0;
		while (fscanf(f, "%s", encoding) == 1) {
			int ascii;
			if (strcmp(encoding, "ENCODING") == 0) {
				fscanf(f, "%d", &ascii);
				if ((int)string[i] == ascii) {
					gasit = 1;
					break;
				}
			}
		}
		if (gasit == 1) {
			char string1[1000];
			while (fscanf(f, "%s", string1) == 1) {
				if (strcmp(string1, "DWIDTH") == 0) {
					// caut datele necesare pentru scriere
					fscanf(f, "%d %d", &dwx, &dwy);
				}
				if (strcmp(string1, "BBX") == 0) {
					fscanf(f, "%d %d %d %d", &bbw, &bbh, &bbxoff, &bbyoff);
				}
				if (strcmp(string1, "BITMAP") == 0)
					break;
			}
			for (int i = 0; i < bbh; i++) {
				char string2[1000];
				fscanf(f, "%s", string2);
				int bits = (int)strtol(string2, NULL, 16);
				// din string in int pt a verifica biti
				// (baza 16 pt ca 15 = 1111 si asa am toate posibilitatile)
				int bitscount = strlen(string2) * 4; // fiecare cifra 4 biti
				for (int j = 0; j < bbw; j++) {
					// vf bit cu bit daca trebuie colorat
					if ((bits >> (bitscount - 1 - j)) & 1) {
						// transformare in coordonate carteziene
						int x1 = xcurent + bbxoff + j;
						int y1 = ycurent + bbyoff + (bbh - 1 - i);
						draw_pixel(istoric[*index_curent], x1, y1,
								   (unsigned char)r, (unsigned char)g,
								   (unsigned char)b);
					}
				}
			}
			xcurent += dwx; // trec la urmatorul x si y
			ycurent += dwy;
		}
	}
}

void font_load_lsystem(char x[256], struct transf *istoric,
					   int *index_curent, int *maxim_incarcat)
{
	char fisier[256], fisier_font[256];
	if (strcmp(x, "LSYSTEM") == 0) {
		scanf("%s", fisier);
		FILE *f = fopen(fisier, "r");
		if (!f) {
			printf("Failed to load %s\n", fisier);
			return;
		}

			lsystem(index_curent, maxim_incarcat, f, istoric, fisier);
			fclose(f);
		} else if (strcmp(x, "LOAD") == 0) {
			scanf("%s", fisier);
			FILE *f = fopen(fisier, "r");
			if (!f) {
				printf("Failed to load %s\n", fisier);
				return;
			}

			load(index_curent, maxim_incarcat, f, istoric, fisier);
			fclose(f);
		} else if (strcmp(x, "FONT") == 0) {
			scanf("%s", fisier_font);
			FILE *f = fopen(fisier_font, "r");
			if (!f) {
				printf("Failed to load %s\n", fisier_font);
				return;
			}
			font(istoric, index_curent, maxim_incarcat, f, fisier_font);
			fclose(f);
		}
}

int main(void)
{
	char x[256];
	struct transf *istoric = calloc(1000, sizeof(struct transf));
	// 0 pentru a evita free la random
	int index_curent = -1, maxim_incarcat = -1, p = 0;

	while (scanf("%s", x) == 1) {
		if (strcmp(x, "DERIVE") == 0 && index_curent == -1) {
			printf("No L-system loaded\n");
			continue;
		}
		if (strcmp(x, "EXIT") == 0)
			break;

		if (strcmp(x, "FONT") == 0 || strcmp(x, "LSYSTEM") == 0 ||
			strcmp(x, "LOAD") == 0) {
			font_load_lsystem(x, istoric, &index_curent, &maxim_incarcat);
		} else if (strcmp(x, "TURTLE") == 0) {
			int copy = verificare_tip(istoric, index_curent, 1); // ultimul lsys
			int copy1 = verificare_tip(istoric, index_curent, 2); // ultima img
			if (copy1 == -1) { // daca nu exista skip
				printf("No image loaded\n");
				continue;
			}
			if (copy == -1) {
				printf("No L-system loaded\n");
				continue;
			}
			turtle(&index_curent, &maxim_incarcat, istoric, copy, copy1);
		} else if (strcmp(x, "TYPE") == 0) {
			int copy = verificare_tip(istoric, index_curent, 2);
			int copy1 = verificare_tip(istoric, index_curent, 3);
			if (copy == -1) {
				printf("No image loaded\n");
				continue;
			} else if (copy1 == -1) {
				printf("No font loaded\n");
				continue;
			}

			FILE *f = fopen(istoric[copy1].nume_fisier, "r");
			if (!f) {
				printf("No image loaded\n");
				continue;
			} else {
				type(istoric, &index_curent, &maxim_incarcat, f, copy);
			}
			fclose(f);
			printf("Text written\n");
		} else if (strcmp(x, "BITCHECK") == 0) {
			int copy = verificare_tip(istoric, index_curent, 2);
			if (copy == -1) {
				printf("No image loaded\n");
				continue;
			}
		} else if (strcmp(x, "SAVE") == 0) {
			save(&index_curent, istoric);
		} else if (strcmp(x, "UNDO") == 0) {
			if (index_curent >= 0) {
				index_curent--;
			} else {
				printf("Nothing to undo\n");
			}
		} else if (strcmp(x, "REDO") == 0) {
			if (index_curent == maxim_incarcat) {
				printf("Nothing to redo\n");
				continue;
			}
			redo(&index_curent, &maxim_incarcat, istoric);
		} else if (strcmp(x, "DERIVE") == 0) {
			int copy = verificare_tip(istoric, index_curent, 1);
			if (copy != -1) {
				derivare(p, istoric[copy], 1);
			} else {
				printf("No L-system loaded\n");
			}
		}
	}
	func_free(istoric, maxim_incarcat);
}
