(require "mcclim")
(in-package :clim-user)
(defconstant +order+ 51)
(defconstant +interval+ (/ 10 (1- +order+)))
(defconstant nb '(-1.0 -0.7 0.0 0.2))
(defconstant nm '(-0.65 -0.35 0.2 0.2))
(defconstant ns '(-0.3 0.0 0.2 0.0))
(defconstant nz '(-0.05 0.0 0.05 0.0))
(defconstant ze '(-0.05 0.05 0.05 0.05))
(defconstant pz '(0.0 0.05 0.0 0.05))
(defconstant ps '(0.0 0.3 0.0 0.2))
(defconstant pm '(0.35 0.65 0.2 0.2))
(defconstant pb '(0.7 1.0 0.2 0.0))

;;Membership functions are implemented as vectors.

;;not really "normalize"
(defun normalize (value)
  (cond ((< value -5) -5)
	((> value 5) 5)
	(t value)))

;;map the normalized values to real values. 
(defun map-to-real (des)
  (loop for x in des collect (* 5 x)))

;;Find the index of a given value in the membership vector.
(defun getIndex (value)    
  (round (/ (- value -5)
	    +interval+)))
;;This function converts the membership description into membership
;;vectors.
(defun generate-membership (description)
  (destructuring-bind (lower upper left right) description
    (let* ((membership (make-array +order+ :initial-element 0))
	   (starting (getIndex (- lower left)))
	   (end (getIndex (+ upper right)))
	   (lower-index (getIndex lower))
	   (upper-index (getIndex upper)))
      (loop for x from starting to end
	 do (cond
	      ((and (= left 0) (<= x upper-index))
	       (setf (aref membership x) 1))
	      ((and (not (= left 0)) (<= x lower-index))
	       (setf (aref membership x) (* (/ 1 left)
					    (* (- x starting)
					       +interval+))))
	      ((and (>= x lower-index) (<= x upper-index))
	       (setf (aref membership x) 1))
	      ((and (>= x upper-index) (= right 0))
	       (setf (aref membership x) 1))
	      ((and (> x upper-index) (not (= right 0)))
	       (setf (aref membership x) (- (* (/ 1 right)
					       (* (- x end)
						  +interval+)))))))
      membership)))

(defun from_to_fn (member1 member2)
  (let ((new (copy-seq member1)))
    (setf (nth 1 new) (nth 1 member2)
	  (nth 3 new) (nth 3 member2))
    new))

;;This function reads a rule file and generates a set of rules
(defun read-rule (stream)
  (loop for rule = (read stream nil nil) then (read stream nil nil)
     and number = 1 then (1+ number)
     until (null rule)
     collect (make-instance 'rule
			    :PE (generate-membership (map-to-real (eval (pop rule))))
			    :CPE (generate-membership (map-to-real (eval (pop rule))))
			    :DH (generate-membership (map-to-real (eval (pop rule))))
			    :number number)))

(defclass rule ()
  ((PE :accessor PE :initarg :PE)
   (CPE :accessor CPE :initarg :CPE)
   (deltaH :accessor DH :initarg :DH)
   (number :accessor num :initarg :number)))

;;Calculate the degree of a value in a membership function
(defun getDegree (member value)
  (aref member (getIndex value)))

;;Perform the "min" cut.
(defun minimize (rule PE CPE) ;;last element denotes the rule number
  (make-array (1+ +order+)
	      :initial-contents
	      (loop with result = (list (num rule))
		   and minimizer = (min (getDegree (PE rule) PE)
					(getDegree (CPE rule) CPE))
		   for x across (DH rule)
		   collect (min minimizer x) into tmp
		   finally (return (append tmp result)))))

;;Composite the output of each rule together. 
(defun maximize (output-list)
  (if (null (cdr output-list))
      (car output-list)
      (do ((x 0 (1+ x))
	   (result (make-array +order+))
	   (out1 (car output-list))
	   (out2 (maximize (cdr output-list))))
	  ((= x +order+) result)
	(if (< (aref out1 x)
	       (aref out2 x))
	    (setf (aref result x) (aref out2 x))
	    (setf (aref result x) (aref out1 x))))))

;;The FLC controller.
(defun controller (rule-list PE CPE func rank-func)
  (let* ((nPE (normalize PE))
	 (nCPE (normalize CPE))
	 (output-list (loop for rule in rule-list
			 collect (minimize rule nPE nCPE)))
	 (composited-output (maximize output-list)))
    (format t ">>> Rule ~A is fired. " (funcall rank-func output-list composited-output))
    (funcall func composited-output)))

;;The plant
(defun plant (DH)
  (format t "DH:~A " DH)
  (if (< DH 0)
      (* -1 0.7 (expt (abs DH)
		      0.75))
      (* 0.7 (expt DH 0.75))))

;;An auxiliary function used by Mean of Maxima.
;;It counts the number of maximum point in a vector,
;;and it also returns the sum of maximum points
(defun count-max (output)
  (do* ((x 1 (1+ x))
	(maxval (aref output 0))
	(result 0)
	(num 1)
	(tmp 0))
       ((= x +order+) (values (+ (* -5 num)
				 (* result +interval+)) num))
    (setf tmp (aref output x))
    (cond
      ((> tmp maxval) (setf maxval tmp num 1 result x))
      ((= tmp maxval) (incf num) (incf result x)))))

(defun mom (composited-out)
  (multiple-value-bind (maxval num)
      (count-max composited-out)
    (normalize (/ maxval num))))

;;Find out which rule is fired with the highest degree.
(defun ranking-mom (output-list composited-out)
  (flet ((ranking (output maxval)
	   (if (null output)
	       -1
	       (loop for y from 0 below +order+
		  count (if (= maxval (aref output y)) t)))))
    (let ((maxval (loop for x across composited-out maximize x)))
       (loop with highest-rank = 0
	  and result = nil 
	  for x in output-list
	  and rank = (ranking x maxval) then (ranking x maxval)
	  do (if (>= rank highest-rank) (setf highest-rank rank
					      result x))
	  finally (return (aref result +order+))))))

(defun ranking-coa (output-list nothing)
  (declare (ignore nothing))
  (let ((maxval 0)
	(highest nil)
	(current-area nil))
    (dolist (output output-list)
      (setf current-area (calculate-area output))
      (if (> current-area maxval)
	  (setf maxval current-area
		highest output)))
    (aref highest +order+)))

;;A auxiliary function used by COA
(defun calculate-area (output)
  (let ((length (array-total-size output)))
    (loop for x from 1 to (1- length)
       sum (+ (* 1 (min (aref output x)
			(aref output (1- x))))
	      (* 1/2 1 (abs (- (aref output x)
			       (aref output (1- x)))))))))

(defun coa (composited-out)
  (let ((area-vector (make-array +order+)))
    (loop for x from 1 to (1- +order+)
	do (setf (aref area-vector x)
		 (calculate-area (subseq composited-out 0 (1+ x)))))
    (do* ((x 0 (1+ x))
	  (moa (/ (aref area-vector (1- +order+)) 2))
	  (minimal (abs (- moa (aref area-vector 0))))
	  (result 0))
	((= x +order+) (+ (* (round result) +interval+) -5))
      (let ((diff (abs (- (aref area-vector x) moa)))) 
	(if (<= diff minimal)
	  (setf result x minimal diff))))))
      
          
(defun test (initial-p rule-list defuzzyfunc ranking-func)
  (let* ((P initial-p)
	 (PE (- P 500))
	 (CPE 0))
    (dotimes (x 41)
      (setf P (+ (plant (controller rule-list PE CPE defuzzyfunc ranking-func))
		 P)
	    CPE (- (- P 500) PE)
	    PE (- P 500))
      (format t "P:~A PE:~A CPE:~A Time:~A~%" P PE CPE (1+ x)))))

