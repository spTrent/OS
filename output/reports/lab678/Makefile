PDFLATEX ?= pdflatex
ROOT := $(abspath ../../..)
BUILD := $(ROOT)/tmp/lab678-report
FONTS := $(ROOT)/tmp/pdfs/reports/texmf

.PHONY: pdf
pdf:
	mkdir -p "$(BUILD)" "$(ROOT)/output/pdf"
	TEXMFHOME="$(FONTS)" $(PDFLATEX) -interaction=nonstopmode -halt-on-error -output-directory="$(BUILD)" report.tex
	TEXMFHOME="$(FONTS)" $(PDFLATEX) -interaction=nonstopmode -halt-on-error -output-directory="$(BUILD)" report.tex
	cp "$(BUILD)/report.pdf" "$(ROOT)/output/pdf/lab678_report.pdf"
