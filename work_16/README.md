사용할 결과는 다음과 같다.

```
Students loaded: 32033

Search Result
ID      : 100001
Name    : Liam
Korean  : 89
English : 16
Math    : 66
Total   : 171

ID      : 100743
Name    : Liam
Korean  : 67
English : 50
Math    : 8
Total   : 125

ID      : 102534
Name    : Liam
Korean  : 84
English : 54
Math    : 78
Total   : 216

ID      : 103283
Name    : Liam
Korean  : 59
English : 61
Math    : 90
Total   : 210

ID      : 109860
Name    : Liam
Korean  : 72
English : 83
Math    : 62
Total   : 217
(5 matches)

Search Result
ID      : 100068
Name    : Ryan
Korean  : 81
English : 79
Math    : 13
Total   : 173

ID      : 100738
Name    : Ryan
Korean  : 38
English : 17
Math    : 63
Total   : 118

ID      : 100810
Name    : Ryan
Korean  : 26
English : 61
Math    : 43
Total   : 130

ID      : 101481
Name    : Ryan
Korean  : 32
English : 57
Math    : 72
Total   : 161

ID      : 102532
Name    : Ryan
Korean  : 49
English : 30
Math    : 72
Total   : 151

ID      : 102616
Name    : Ryan
Korean  : 5
English : 34
Math    : 91
Total   : 130

ID      : 103277
Name    : Ryan
Korean  : 47
English : 77
Math    : 53
Total   : 177

ID      : 103338
Name    : Ryan
Korean  : 55
English : 2
Math    : 39
Total   : 96

ID      : 104020
Name    : Ryan
Korean  : 70
English : 16
Math    : 36
Total   : 122
(9 matches)

Search Result
Name    : Nobody
Not found

Comparison Results

K      Sequential     Quick + Binary
--------------------------------------
1      32033          633270
2      64066          633285
5      160165         633334
10     320330         633417
15     480495         633496
20     640660         633572
25     800825         633651
30     960990         633732
50     1601650        634048
100    3203300        634839
200    6406600        636447
500    16016500       641252
1000   32033000       649186
2000   64066000       665022
5000   160165000      712835
10000  320330000      792356

Quick sort comparisons (included once per K): 633255
Quick + Binary becomes cheaper than Sequential from K = 20
Result mismatches between methods: 0
```

# 분석

## 검색 횟수 K의 값 선택 이유

검색을 한 번만 할때의 순차 탐색의 유리함을 보이기 위해 시작값을 1로, 두 탐색 방법의 차이를 보는데 충분하다고 생각한 값인 10000을 최댓값으로 잡았다.

예상되는 퀵 정렬+이진 탐색의 손익 분기점인 633255/(32033-16)=19.7787 회를 토대로 1~30회까진 증가 폭을 촘촘히 하였고, 50 이후 구간부터는 추세를 보기 위해 약 2배씩 증가시켰다.

## K 증가에 따른 비교 횟수 변화 및 추세 분석

| K | 순차 | 퀵+이진 |
|---|---|---|
|1|32033| 633270|
|2|64066| 633285|
|5 |160165 | 633334|
|10 |320330 | 633417|
|15 |480495 | 633496|
|20 |640660 | 633572|
|25|800825 | 633651|
|30|960990 | 633732|
|50|1601650 | 634048|
|100|3203300|634839|
|200|6406600|636447|
|500|16016500|641252|
|1000|32033000|649186|
|2000|64066000|665022|
|5000|160165000|712835|
|10000|320330000|792356|

먼저, 퀵 정렬에 필요한 최초 비교 횟수는 고정적으로 633255회가 발생하고, 이는 median-3 피벗 선택 방식을 사용한 결과이다.

순차 탐색의 경우 K가 1씩 증가할수록 비교 횟수는 32033회씩 고정적으로 증가하는 것을 확인할 수 있다.

반면, 이진 탐색의 경우 K가 1씩 증가할수록 비교 횟수는 약 15회씩 증가하는 것을 확인할 수 있다.

이는, 32033개의 학생 데이터를 모두 비교하는 순차 탐색과, log2 32033의 값인 약 15회만큼 비교하는 이진 탐색의 차이를 보여주는 결과이다.

그렇기에, K가 높아질수록 순차 탐색의 비교 횟수가 퀵 정렬을 포함한 이진 탐색의 비교 횟수를 따라잡게 되고, 그 결과 위에서 계산한 손익 분기점인 K=20에서 비교 횟수의 역전이 발생하였다.

이후로도 K의 값이 높아짐에 따라 두 탐색 방법의 비교 횟수는 크게 벌어지는 것을 확인할 수 있다.

## 정렬 비용 고려시 두 탐색 방법의 장단점

탐색의 횟수가 적을 땐, 따로 정렬 비용이 발생하지 않는 순차 탐색이 비용 측면에서 장점을 갖는다.

그러나, 탐색의 횟수가 많아지면, 순차 탐색의 비교 횟수가 배로 증가하고, 퀵 정렬의 정렬 비용을 뛰어넘는 지점이 생기기에, 이 경우에선 퀵 정렬 + 이진 탐색이 비용 측면에서 장점을 갖는다.
