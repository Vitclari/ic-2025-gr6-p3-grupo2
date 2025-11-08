/*paralelizacion de datos en dct, como se menciona en el main dct direct e invert han sido paralizados en el main, ya que presenta mejor rendimiento*/
#include "dct.h"
#include "image.h"
#include <math.h>

void dct::direct(float **dct, const Block<float> &matrix, int channel)
{
    int m = matrix.size;
    int n = m;

    float ci, cj, dct1;

    for (int i = 0; i < m; i++) {
        for (int j = 0; j < n; j++) {
            if (i == 0)
                ci = 1 / sqrt(m);
            else
                ci = sqrt(2) / sqrt(m);
            if (j == 0)
                cj = 1 / sqrt(n);
            else
                cj = sqrt(2) / sqrt(n);

            float sum = 0;
            for (int k = 0; k < m; k++) {
                for (int l = 0; l < n; l++) {
                    sum += matrix.get_pixel(k, l, channel) * 
                           cos((2 * k + 1) * i * M_PI / (2 * m)) * 
                           cos((2 * l + 1) * j * M_PI / (2 * n));
                }
            }
            dct[i][j] = ci * cj * sum;
        }
    }
}

void dct::inverse(Block<float> &idctMatrix, float **dctMatrix, int channel, float min, float max){

    float Cu, Cv;
    int size = idctMatrix.size;
                   
    for (int i = 0; i < size; ++i) {
        for (int j = 0; j < size; ++j) { 
            float sum = 0.0;
            for (int u = 0; u < size; u++) {
                for (int v = 0; v < size; v++) {
                    if (u == 0)
                        Cu = 1./sqrt(2.0);
                    else
                        Cu = 1.0;

                    if (v == 0)
                        Cv = 1./sqrt(2.0);
                    else
                        Cv = (1.0);  

                    sum += (dctMatrix[u][v] * cos((2 * i + 1) * u * M_PI / (size*2)) *
                            cos((2 * j + 1) * v * M_PI / (size*2)));
                }               
            }
            idctMatrix.set_pixel(i, j, channel, (float)(0.25 * Cu * Cv * sum));        
        }
    }    
 }
 
void dct::normalize(float **DCTMatrix, int size){
    float max_v=-99999999.0, min_v=999999999.0;
      /* Se paraleliza este doble bucle con OpenMP para calcular de forma concurrente los valores minimos y maximos
       - collapse(2) combina los dos bucles (i y j) en uno solo para repartir mejor las iteraciones.
       - reduction(min:min_v) y reduction(max:max_v) garantiza que todos tengan su propio min y max para realizar un calculo correcto de manera global*/
    #pragma omp parallel for collapse(2) reduction(min:min_v) reduction(max:max_v)
    for (int i=0;i<size;i++){
        for (int j=0;j<size;j++){
            if (DCTMatrix[i][j] < min_v) min_v=DCTMatrix[i][j];
            if (DCTMatrix[i][j] > max_v) max_v=DCTMatrix[i][j];
        }
    }
    /* Se vuelve a paralelizar el doble bucle para normalizar todos los valores de la matriz DCT.
       Cada píxel (i,j) puede ser procesado de forma independiente.
       - collapse(2) fusiona ambos bucles y reparte las iteraciones entre los hilos. */
    #pragma omp parallel for collapse(2)
    for (int i=0;i<size;i++){
        for (int j=0;j<size;j++){
            DCTMatrix[i][j] = 255.0 * (DCTMatrix[i][j] -min_v)/ (max_v - min_v);
        }
    }
}

void dct::assign(float **DCTMatrix, Block<float> &block, int channel){
    #pragma omp parallel for collapse(2)
    for (int i=0;i<block.size;i++){
        for (int j=0;j<block.size;j++){
            block.set_pixel(i, j, channel, (float)DCTMatrix[i][j]);
        }
    }
}

float **dct::create_matrix(int x_size, int y_size){
    float **m = new float*[x_size]; //(float**)calloc(dimX, sizeof(float*));
    float *p = new float[x_size*y_size];//(float*)calloc(dimX*dimY, sizeof(float));
    for(int i=0; i<x_size;i++){
        m[i] = &p[i*y_size];
    }
    return m;
}

void dct::delete_matrix(float **m){
    delete [] m[0];
    delete [] m;
}
