/*En este archivo se ha realizado la paralizacion de funciones mediante async*/
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include "png.h"
#include <vector>
#include <assert.h>
#include <iostream>
#include <memory>
#include "utils/image.h"
#include "utils/dct.h"
#include <string>
#include <chrono>
#include <future>


Image<float> get_srm_3x3() {
    Image<float> kernel(3, 3, 1);
    kernel.set(0, 0, 0, -1); kernel.set(0, 1, 0, 2); kernel.set(0, 2, 0, -1);
    kernel.set(1, 0, 0, 2); kernel.set(1, 1, 0, -4); kernel.set(1, 2, 0, 2);
    kernel.set(2, 0, 0, -1); kernel.set(2, 1, 0, 2); kernel.set(2, 2, 0, -1);
    return kernel;
}

Image<float> get_srm_5x5() {
    Image<float> kernel(5, 5, 1);
    kernel.set(0, 0, 0, -1); kernel.set(0, 1, 0, 2); kernel.set(0, 2, 0, -2); kernel.set(0, 3, 0, 2); kernel.set(0, 4, 0, -1);
    kernel.set(1, 0, 0, 2); kernel.set(1, 1, 0, -6); kernel.set(1, 2, 0, 8); kernel.set(1, 3, 0, -6); kernel.set(1, 4, 0, 2);
    kernel.set(2, 0, 0, -2); kernel.set(2, 1, 0, 8); kernel.set(2, 2, 0, -12); kernel.set(2, 3, 0, 8); kernel.set(2, 4, 0, -2);
    kernel.set(3, 0, 0, 2); kernel.set(3, 1, 0, -6); kernel.set(3, 2, 0, 8); kernel.set(3, 3, 0, -6); kernel.set(3, 4, 0, 2);
    kernel.set(4, 0, 0, -1); kernel.set(4, 1, 0, 2); kernel.set(4, 2, 0, -2); kernel.set(4, 3, 0, 2); kernel.set(4, 4, 0, -1);
    return kernel;
}

Image<float> get_srm_kernel(int size) {
    assert(size == 3 || size == 5);
    switch(size){
        case 3:
            return get_srm_3x3();
        case 5:
            return get_srm_5x5();
    }
    return get_srm_3x3();
}


Image<unsigned char> compute_srm(const Image<unsigned char> &image, int kernel_size) {
    auto begin = std::chrono::steady_clock::now();
    std::cout<<"Computing SRM "<<kernel_size<<"x"<<kernel_size<<"..."<<std::endl;          
    Image<float> srm = image.to_grayscale().convert<float>();
    srm = srm.convolution(get_srm_kernel(kernel_size));
    srm = srm.abs().normalized();
    srm = srm * 255;
    Image<unsigned char> result = srm.convert<unsigned char>();
    auto end = std::chrono::steady_clock::now();
    std::cout<<"SRM elapsed time: "<<std::chrono::duration_cast<std::chrono::milliseconds>(end - begin).count()<<"ms"<<std::endl;
    return result;
}

Image<unsigned char> compute_dct(const Image<unsigned char> &image, int block_size, bool invert) {
    auto begin = std::chrono::steady_clock::now();
    std::cout<<"Computing"; 
    if (invert) std::cout<<" inverse";
    else std::cout<<" direct";
    std::cout<<" DCT "<<block_size<<"x"<<block_size<<"..."<<std::endl;
    Image<float> grayscale = image.convert<float>().to_grayscale();
    std::vector<Block<float>> blocks = grayscale.get_blocks(block_size);

    for(int i=0;i<blocks.size();i++){
        float **dctBlock = dct::create_matrix(block_size, block_size);
        dct::direct(dctBlock, blocks[i], 0);
        if (invert) {
          for(int k=0;k<blocks[i].size/2;k++)
            for(int l=0;l<blocks[i].size/2;l++)
              dctBlock[k][l] = 0.0;
          dct::inverse(blocks[i], dctBlock, 0, 0.0, 255.);
        }else dct::assign(dctBlock, blocks[i], 0);
        dct::delete_matrix(dctBlock);
    }
    Image<unsigned char> result = grayscale.convert<unsigned char>();
    auto end = std::chrono::steady_clock::now();
    std::cout<<"DCT elapsed time: "<<std::chrono::duration_cast<std::chrono::milliseconds>(end - begin).count()<<"ms"<<std::endl;
    return result;
}

Image<unsigned char> compute_ela(const Image<unsigned char> &image, int quality){
    std::cout<<"Computing ELA..."<<std::endl;
    auto begin = std::chrono::steady_clock::now();
    Image<unsigned char> grayscale = image.to_grayscale();
    save_to_file("_temp.jpg", grayscale, quality);
    Image<float> compressed = load_from_file("_temp.jpg").convert<float>();
    compressed = compressed + (grayscale.convert<float>()*(-1));
    compressed = compressed.abs().normalized() * 255;
    Image<unsigned char> result = compressed.convert<unsigned char>();
    auto end = std::chrono::steady_clock::now();
    std::cout<<"ELA elapsed time: "<<std::chrono::duration_cast<std::chrono::milliseconds>(end - begin).count()<<"ms"<<std::endl;
    return result;
}

int main(int argc, char **argv) {
    if(argc == 1) {
        std::cerr<<"Image filename missing from arguments. Usage ./dct <filename>"<<std::endl;
        exit(1);
    }
    auto start = std::chrono::high_resolution_clock::now();
    int block_size=8;
    Image<unsigned char> image = load_from_file(argv[1]);
    // Lazamos en un hilo el la funcion compute_srm, este devolvera un future el cual guardamos en una variable de su tipo
    //para ahorra tiempo de tener que definir su tipo en las siguientes se usara auto
    std::future<Image<unsigned char>>srm3x3 = std::async(std::launch::async, compute_srm, image, 3);
    auto future_png1 = std::async(std::launch::async, save_to_file,"srm_kernel_3x3.png", srm3x3.get(),100);
    //Se calcula mediante el algortimo una imagen que genera este
    auto future_png2 = std::async(std::launch::async, compute_srm, image, 5);
    //Se guarda la imagen
    auto future_png2_save = std::async(std::launch::async, save_to_file, "srm_kernel_5x5.png", future_png2.get(),100);
    //Se calcula mediante el algortimo una imagen que genera este
    auto future_png3 = std::async(std::launch::async, compute_ela, image, 90);
    //Se guarda la imagen
    auto future_png3_save = std::async(std::launch::async, save_to_file, "ela.png", future_png3.get(),100);
    //Se calcula mediante el algortimo una imagen que genera este
    auto future_png4 = std::async(std::launch::async, compute_dct, image, block_size, true);
     //Se guarda la imagen
    auto future_png4_save = std::async(std::launch::async, save_to_file, "dct_invert.png", future_png4.get(),100);
    //Se calcula mediante el algortimo una imagen que genera este
    auto future_png5 = std::async(std::launch::async, compute_dct, image, block_size, false);
    //Se guarda la imagen
    auto future_png5_save = std::async(std::launch::async, save_to_file, "dct_direct.png", future_png5.get(),100);
    //Se espera a los siguientes procesos para que no terminen antes y esperen al main para calcular tiempos correctamente
    future_png1.wait();
    // se esperan los guardados ya que los no future no se han gastado
    future_png2_save.wait();
    future_png3_save.wait();
    future_png4_save.wait();
    future_png5_save.wait();
    auto end = std::chrono::high_resolution_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(end-start);
    std::cout<<"Completed in: "<<elapsed.count()<<"ms"<<std::endl;

    return 0;
}
