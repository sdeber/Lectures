(defvar initial-cluster-list nil)
(defvar set-of-points nil)
(defvar distance-matrix nil)
(defun generate-points (x-range y-range num)
  (setf set-of-points
     (let ((tmp (make-array num)))
       (loop for x from 0 below num
	  do (setf (aref tmp x) (cons (random x-range)
				      (random y-range)))
	  finally (return (delete-duplicates tmp :test #'equal))))))
  
(defun generate-distance (num-of-points)
  (setf distance-matrix
	(make-array '(num-of-points num-of-points)
		    :initial-element 0)))

(defun Eucilean (p1 p2)
  (sqrt (+ (expt (- (car p1) (car p2))
		 2)
	   (expt (- (cdr p1) (cdr p2))
		 2))))

(defun initialize-distance-matrix (num-of-points)
  (loop for x from 0 below num-of-points
       do (loop for y from 0 below num-of-points
	       do (setf (aref distance-matrix x y)
			(Eucilean (aref set-of-points x)
				  (aref set-of-points y))))))

(defun single-linkage (c1 c2)
  (loop for x1 in c1
     minimize (loop for x2 in c2
		 minimize (aref distance-matrix x1 x2))))

(defun complete-linkage (c1 c2)
  (if (equal c1 c2)
      0
      (loop for x1 in c1
	 maximize (loop for x2 in c2
		     maximize (aref distance-matrix x1 x2)))))

(defun average-linkage (c1 c2)
  (if (equal c1 c2)
      0
      (loop for x1 in c1
	 sum (loop for x2 in c2
		sum (aref distance-matrix x1 x2))
	 into tmp
	 finally (return (/ tmp (+ (length c1)
				   (length c2)))))))

(defun merge-cluster (c1 c2 cluster-list)
  (let* ((new-cluster (append c1 c2))
	 (new-cluster-list (remove c1
				   (remove c2 cluster-list
					   :test #'equal)
				   :test #'equal)))
    (push new-cluster new-cluster-list)
    new-cluster-list))

(defun search-and-merge (cluster-list distance-function)
  (do* ((tmp cluster-list)
	(x (pop tmp) (pop tmp))
	(result-x x)
	(result-y nil)
	(minimal nil))
       ((null x) (merge-cluster result-x result-y cluster-list))
    (multiple-value-bind (cluster distance)
	(do* ((tmp cluster-list)
	      (y (pop tmp) (pop tmp))
	      (distance (funcall distance-function x y)
			(funcall distance-function x y))
	      (minimal nil)
	      (result nil))
	     ((null y) (values result minimal))
	  (cond ((= 0 distance))
		((null minimal) (setf minimal distance
				      result y))
		((<= distance minimal) 
		 (setf minimal distance result y))))
      (cond
	((null minimal) (setf minimal distance
			      result-y cluster))
	((<= distance minimal) (setf minimal distance
				    result-y cluster
				    result-x x))))))


(defun run (cluster-list distance-func)
  (let ((new-cluster-list
	 (search-and-merge cluster-list distance-func)))
    (if (= 1 (list-length new-cluster-list))
	(list new-cluster-list)
	(append (list new-cluster-list) (run new-cluster-list distance-func)))))
	
  




    
    