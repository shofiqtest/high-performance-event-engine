.PHONY: build clean docker push

build:
	cmake -B build -DCMAKE_BUILD_TYPE=Release
	cmake --build build --config Release -j4

clean:
	cmake --build build --target clean

docker:
	docker build -t eventengineacr.azurecr.io/event-engine:v1 .

push: docker
	az acr login --name eventengineacr
	docker push eventengineacr.azurecr.io/event-engine:v1
