.PHONY: all clean run video

NVHPC=/opt/nvidia/hpc_sdk/Linux_x86_64/26.1
IDIR=./src
BDIR=./build
OUTPUT=./output
MEDIA=./media

COMPILER=nvcc
CFLAGS = -I$(IDIR) \
	-I$(NVHPC)/cuda/13.1/targets/x86_64-linux/include \
	-I/usr/include/opencv4 \
	-L/usr/lib/x86_64-linux-gnu \
	-lopencv_core -lopencv_imgcodecs -lopencv_imgproc \
	--std=c++17

SRC := $(wildcard src/*.cpp src/*.cu)
OBJ := $(patsubst src/%.cpp,$(BDIR)/%.o,$(patsubst src/%.cu,$(BDIR)/%.o,$(SRC)))

TARGET = $(BDIR)/cuda_demo

all: $(TARGET)

$(BDIR)/%.o: src/%.cpp
	@mkdir -p $(BDIR)
	$(COMPILER) $(CFLAGS) -c $< -o $@

$(BDIR)/%.o: src/%.cu
	@mkdir -p $(BDIR)
	$(COMPILER) $(CFLAGS) -c $< -o $@

$(TARGET): $(OBJ)
	$(COMPILER) $(CFLAGS) $^ -o $@

$(OUTPUT)/out.mp4: $(OUTPUT)/frame_0001.png
	@mkdir -p $(MEDIA)
	ffmpeg -framerate 60 -i $(OUTPUT)/frame_%04d.png -c:v libx264 -pix_fmt yuv420p -crf 18 $(MEDIA)/out.mp4

run: $(TARGET)
	$(TARGET) $(ARGS)

clean:
	rm -rf $(BDIR)/*
	rm -rf $(OUTPUT)/*
	rm -rf $(MEDIA)/*

video: $(OUTPUT)/out.mp4
