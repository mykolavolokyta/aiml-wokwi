IMAGE := roomlight-idf:5.5.2
.PHONY: build image test
image:
	docker build -t $(IMAGE) docker
build: image
	docker run --rm -v "$(CURDIR):/workspace" -w /workspace $(IMAGE) idf.py -C firmware build
test: image
	docker run --rm -v "$(CURDIR):/workspace" -w /workspace $(IMAGE) bash tests/run.sh
